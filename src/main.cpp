#include <Arduino.h>
#include <SerialCommand.h>
#include <StatusLed.h>
#include <WifiManager.h>

#include "Commands.h"

StatusLed led;
WifiManager wifi;
SerialCommand commands(Serial);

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
}
