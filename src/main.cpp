#include <Arduino.h>
#include "heartbeat.h"
#include <SerialCommand.h>
#include "statusled.h"
#include "wifi/WifiManager.h"

#include "commands/commands.h"

StatusLed led;
WifiManager wifi;
SerialCommand commands(Serial);
Heartbeat heartbeat(Serial, 500);

void setup() {
  Serial.begin(115200);
  led.begin();
  wifi.begin("EFuel-esp32");
  registerCommands(commands, wifi);
}

void loop() {
  commands.update();
  wifi.update();
  led.update(wifi.isConnected());
  heartbeat.update();
}
