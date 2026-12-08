#include "Commands.h"

// UART request/response contract: contracts/UART-Command.md. Update it with every change here.

// Handlers are plain function pointers, so they reach their modules through these.
static WifiManager* wifi_ = nullptr;

static void cmdWifiConnect(const String& args) {
  int sp = args.indexOf(' ');
  String ssid = SerialCommand::urlDecode(sp < 0 ? args : args.substring(0, sp));
  String pass = SerialCommand::urlDecode(sp < 0 ? "" : args.substring(sp + 1));
  if (ssid.isEmpty()) {
    Serial.println("ACTION_RESP WIFI ERROR USAGE");
    return;
  }
  wifi_->connect(ssid, pass);
}

static void cmdStatus(const String& args) {
  if (args == "WIFI")
    wifi_->printStatus();
  else
    Serial.println("ACTION_RESP STATUS ERROR USAGE");
}

void registerCommands(SerialCommand& commands, WifiManager& wifi) {
  wifi_ = &wifi;
  commands.on("WIFI_CONNECT", cmdWifiConnect);
  commands.on("STATUS", cmdStatus);
}
