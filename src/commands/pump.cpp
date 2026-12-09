#include "commands/pump.h"

#include "commands/commands.h"
#include "pump/pump.h"

static void cmdPump(const String& args) {
  if (args != "ON" && args != "OFF") {
    ack("PUMP", false);
    return;
  }
  pumpSet(args == "ON");
  ack("PUMP", true);
}

void printPumpStatus() { Serial.printf("EVENT PUMP %s\n", pumpIsOn() ? "ON" : "OFF"); }

void registerPumpCommands(SerialCommand& commands) {
  pumpBegin();
  commands.on("PUMP", cmdPump);
}
