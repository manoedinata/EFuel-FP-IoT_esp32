#include "BoardCommunication.h"

#include <esp_crt_bundle.h>

bool BoardCommunication::on(const char* name, Handler handler, bool uartOnly) {
  if (count_ >= kMaxCommands) return false;
  names_[count_] = name;
  uartOnly_[count_] = uartOnly;
  handlers_[count_++] = handler;
  return true;
}

bool BoardCommunication::beginMqtt(const char* uri, const char* username, const char* password,
                                   const char* topic) {
  cmdTopic_ = String(topic) + "/cmd";
  outTopic_ = String(topic) + "/out";
  statusTopic_ = String(topic) + "/status";

  esp_mqtt_client_config_t config = {};
  config.broker.address.uri = uri;
  config.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
  config.credentials.username = username;
  config.credentials.authentication.password = password;
  config.session.keepalive = 15;  // the broker reports us offline after 1.5 times this
  config.session.last_will.topic = statusTopic_.c_str();
  config.session.last_will.msg = "offline";
  config.session.last_will.qos = 1;
  config.session.last_will.retain = 1;
  config.buffer.out_size = kMaxReply + 256;  // a whole reply plus its topic and header

  rxQueue_ = xQueueCreate(kRxQueueLines, kMaxLine + 1);
  txQueue_ = xQueueCreate(kTxQueueLines, sizeof(char*));
  mqtt_ = esp_mqtt_client_init(&config);
  if (!rxQueue_ || !txQueue_ || !mqtt_) return false;
  if (xTaskCreate(mqttTxTask, "mqtt_tx", 6144, this, 1, nullptr) != pdPASS) return false;
  esp_mqtt_client_register_event(mqtt_, MQTT_EVENT_ANY, onMqttEvent, this);
  return esp_mqtt_client_start(mqtt_) == ESP_OK;
}

// Runs in the MQTT task, so it must not call handlers or print.
void BoardCommunication::onMqttEvent(void* arg, esp_event_base_t, int32_t id, void* data) {
  auto* self = static_cast<BoardCommunication*>(arg);
  auto* event = static_cast<esp_mqtt_event_handle_t>(data);
  if (id == MQTT_EVENT_CONNECTED) {
    esp_mqtt_client_subscribe(event->client, self->cmdTopic_.c_str(), 1);
    esp_mqtt_client_enqueue(event->client, self->statusTopic_.c_str(), "online", 0, 1, 1, true);
    self->mqttConnected_ = true;
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    self->mqttConnected_ = false;
  } else if (id == MQTT_EVENT_DATA) {
    // A retained request would run again on every reconnect, and could start the pump.
    // A later fragment of a long message is past kMaxLine anyway.
    if (event->retain || event->current_data_offset > 0) return;
    char line[kMaxLine + 1] = {};
    memcpy(line, event->data, min((size_t)event->data_len, kMaxLine));
    xQueueSend(self->rxQueue_, line, 0);  // full: dropped, the host sees no reply
  }
}

// The MQTT client locks its API while it connects or sends, for seconds on a bad link. Calling
// it from here keeps loop(), and so the heartbeat, out of that.
void BoardCommunication::mqttTxTask(void* arg) {
  auto* self = static_cast<BoardCommunication*>(arg);
  char* line;
  for (;;) {
    if (xQueueReceive(self->txQueue_, &line, portMAX_DELAY) != pdTRUE) continue;
    // Not after a disconnect: an old reply would look like the answer to a newer request.
    if (self->mqttConnected_)
      // Not enqueue(): that waits up to 1 s for the MQTT task to wake.
      esp_mqtt_client_publish(self->mqtt_, self->outTopic_.c_str(), line, 0, 0, 0);
    free(line);
  }
}

size_t BoardCommunication::write(const uint8_t* data, size_t len) {
  if (mqtt_) {
    for (size_t i = 0; i < len; i++) {
      if (data[i] == '\n')
        queueReply();
      else if (data[i] != '\r' && reply_.length() < kMaxReply)
        reply_ += (char)data[i];
    }
  }
  return io_.write(data, len);
}

void BoardCommunication::queueReply() {
  if (mqttConnected_ && !reply_.isEmpty()) {
    char* line = strdup(reply_.c_str());
    if (line && xQueueSend(txQueue_, &line, 0) != pdTRUE) free(line);
  }
  reply_ = "";
}

void BoardCommunication::update() {
  while (io_.available()) {
    char c = io_.read();
    if (c == '\n' || c == '\r') {
      handleLine(buf_, false);
      buf_ = "";
    } else if (buf_.length() < kMaxLine) {
      buf_ += c;
    }
  }
  char line[kMaxLine + 1];
  while (rxQueue_ && xQueueReceive(rxQueue_, line, 0) == pdTRUE) handleLine(line, true);
}

void BoardCommunication::handleLine(String line, bool fromMqtt) {
  line.trim();
  if (line.isEmpty()) return;
  int sp = line.indexOf(' ');
  String name = sp < 0 ? line : line.substring(0, sp);
  String args = sp < 0 ? "" : line.substring(sp + 1);
  args.trim();
  for (size_t i = 0; i < count_; i++) {
    if (name == names_[i]) {
      if (fromMqtt && uartOnly_[i])
        printf("ACTION_ACK %s ERROR\n", names_[i]);
      else
        handlers_[i](args);
      return;
    }
  }
  // The name is not echoed back: it could hold anything the host typed.
  println("ACTION_ACK UNKNOWN ERROR");
}

static int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

String BoardCommunication::urlDecode(const String& in) {
  String out;
  out.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) {
    int hi, lo;
    if (in[i] == '%' && i + 2 < in.length() && (hi = hexValue(in[i + 1])) >= 0 &&
        (lo = hexValue(in[i + 2])) >= 0) {
      out += char(hi * 16 + lo);
      i += 2;
    } else {
      out += in[i];  // invalid or incomplete escape is kept literally
    }
  }
  return out;
}

String BoardCommunication::urlEncode(const String& in) {
  String out;
  out.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c == '%' || c == ' ' || c < 0x20 || c == 0x7f) {
      char esc[4];
      snprintf(esc, sizeof(esc), "%%%02X", c);
      out += esc;
    } else {
      out += (char)c;
    }
  }
  return out;
}
