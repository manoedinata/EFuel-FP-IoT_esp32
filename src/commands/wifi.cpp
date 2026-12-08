#include "commands/wifi.h"

// Handlers are plain function pointers, so they reach the module through this.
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

void printWifiStatus() { wifi_->printStatus(); }

void registerWifiCommands(SerialCommand& commands, WifiManager& wifi) {
  wifi_ = &wifi;
  commands.on("WIFI_CONNECT", cmdWifiConnect);
}
