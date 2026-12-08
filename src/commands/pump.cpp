#include "commands/pump.h"

#include "commands.h"

// GPIO10 drives NPN Q3, which switches relay K1 coil: HIGH = relay closed = pump on.
static const uint8_t kRelayPin = 10;

static bool pumpOn = false;

static void cmdPump(const String& args) {
  if (args != "ON" && args != "OFF") {
    ack("PUMP", false);
    return;
  }
  pumpOn = args == "ON";
  digitalWrite(kRelayPin, pumpOn ? HIGH : LOW);
  ack("PUMP", true);
}

void printPumpStatus() { Serial.printf("EVENT PUMP %s\n", pumpOn ? "ON" : "OFF"); }

void registerPumpCommands(SerialCommand& commands) {
  digitalWrite(kRelayPin, LOW);  // set the level first so the pin never goes HIGH at boot
  pinMode(kRelayPin, OUTPUT);
  commands.on("PUMP", cmdPump);
}
