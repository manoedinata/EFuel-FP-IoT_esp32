#include <Arduino.h>

#include "board.h"
#include "commands/commands.h"
#include "heartbeat.h"
#include "statusled.h"
#include "wifi/WifiManager.h"
#if __has_include("mqtt_config.h")
#include "mqtt_config.h"
#endif

StatusLed led;
WifiManager wifi;
BoardCommunication board(Serial);
Heartbeat heartbeat(Serial, 500);  // UART only: MQTT hosts watch the status topic instead

void setup() {
  Serial.begin(115200);
  led.begin();
  wifi.begin("EFuel-esp32");
  registerCommands(board, wifi);
#ifdef MQTT_URI
  board.beginMqtt(MQTT_URI, MQTT_USERNAME, MQTT_PASSWORD, MQTT_TOPIC);
#endif
}

void loop() {
  board.update();
  wifi.update();
  led.update(wifi.isConnected());
  heartbeat.update();
}
