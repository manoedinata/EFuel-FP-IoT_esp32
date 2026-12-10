#pragma once
#include <Arduino.h>
#include <mqtt_client.h>

// Line-based commands "NAME arg arg...", taken from the UART and from an MQTT broker.
// Whatever is printed here goes out on the UART, and each full line also to the broker.
// Contract: contracts/UART-Command.md. Use it from loop() only.
class BoardCommunication : public Print {
 public:
  using Handler = void (*)(const String& args);  // gets the text after NAME

  explicit BoardCommunication(Stream& io) : io_(io) {}

  // False when the table is full. A uartOnly command answers ERROR when it comes over MQTT.
  bool on(const char* name, Handler handler, bool uartOnly = false);

  // Starts the MQTT client, which connects and reconnects on its own. Call once, after WiFi is
  // initialized. Topics are <topic>/cmd, <topic>/out and <topic>/status. Without this call the
  // UART works alone.
  bool beginMqtt(const char* uri, const char* username, const char* password, const char* topic);

  void update();  // call every loop
  void handleLine(String line, bool fromMqtt);

  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* data, size_t len) override;
  using Print::write;

  // Decode %XX escapes (e.g. %20 = space) so argument values can hold spaces.
  // Other characters, including '+' and '#', stay as typed.
  static String urlDecode(const String& in);

  // Escape a value for a reply field: space, '%' and control characters.
  // Control characters must go, or an SSID holding a newline would forge a reply line.
  static String urlEncode(const String& in);

 private:
  static constexpr size_t kMaxCommands = 16;
  static constexpr size_t kMaxLine = 128;

  // The longest reply is a WIFI_SCAN list: 16 networks with fully URL-encoded names.
  static constexpr size_t kMaxReply = 2048;
  static constexpr size_t kRxQueueLines = 8;
  static constexpr size_t kTxQueueLines = 16;

  void queueReply();
  static void onMqttEvent(void* self, esp_event_base_t base, int32_t id, void* data);
  static void mqttTxTask(void* self);

  Stream& io_;
  String buf_;    // UART request being received
  String reply_;  // line being printed, for MQTT
  const char* names_[kMaxCommands] = {};
  Handler handlers_[kMaxCommands] = {};
  bool uartOnly_[kMaxCommands] = {};
  size_t count_ = 0;

  esp_mqtt_client_handle_t mqtt_ = nullptr;
  String cmdTopic_, outTopic_, statusTopic_;
  QueueHandle_t rxQueue_ = nullptr;  // request lines, from the MQTT task to loop()
  QueueHandle_t txQueue_ = nullptr;  // malloc'ed reply lines, from loop() to mqttTxTask()
  volatile bool mqttConnected_ = false;
};
