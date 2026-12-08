#include "commands.h"

#include "commands/wifi.h"

// UART request/response contract: contracts/UART-Command.md. Update it with every change here.

static void cmdStatus(const String& args) {
  if (args == "WIFI")
    printWifiStatus();
  else
    Serial.println("ACTION_RESP STATUS ERROR USAGE");
}

void registerCommands(SerialCommand& commands, WifiManager& wifi) {
  registerWifiCommands(commands, wifi);
  commands.on("STATUS", cmdStatus);
}
