#include "commands/wifi.h"

#include "commands/commands.h"

// Handlers are plain function pointers, so they reach the module through this.
static WifiManager* wifi_ = nullptr;

// A request that starts an action answers one ACTION_ACK line and nothing else. The state
// goes out only in reply to ACTION_RESP, through the print functions below.

static void cmdWifiConnect(const String& args) {
  int sp = args.indexOf(' ');
  String ssid = BoardCommunication::urlDecode(sp < 0 ? args : args.substring(0, sp));
  String pass = BoardCommunication::urlDecode(sp < 0 ? "" : args.substring(sp + 1));
  if (ssid.isEmpty()) {
    ack("WIFI_CONNECT", false);
    return;
  }
  wifi_->connect(ssid, pass);
  ack("WIFI_CONNECT", true);
}

static void cmdWifiDisconnect(const String&) {  // takes no argument
  wifi_->disconnect();
  ack("WIFI_DISCONNECT", true);
}

static void cmdWifiScan(const String& args) {
  if (args == "ON")
    wifi_->setScanMode(true);
  else if (args == "OFF")
    wifi_->setScanMode(false);
  else if (args == "RETRY")
    wifi_->scanNow();
  else
    return ack("WIFI_SCAN", false);
  ack("WIFI_SCAN", true);
}

static void cmdWifiTxPower(const String& args) {
  if (args == "MAX")
    wifi_->setTxPowerMax(true);
  else if (args == "LOW")
    wifi_->setTxPowerMax(false);
  else
    return ack("WIFI_TXPOWER", false);
  ack("WIFI_TXPOWER", true);
}

void printWifiStatus() { wifi_->printStatus(); }
void printWifiScan() { wifi_->printScan(); }
void printWifiTxPower() { wifi_->printTxPower(); }

void registerWifiCommands(BoardCommunication& commands, WifiManager& wifi) {
  wifi_ = &wifi;
  // UART only: over MQTT these could cut the link they came in on, and leak a password.
  commands.on("WIFI_CONNECT", cmdWifiConnect, true);
  commands.on("WIFI_DISCONNECT", cmdWifiDisconnect, true);
  commands.on("WIFI_SCAN", cmdWifiScan, true);
  commands.on("WIFI_TXPOWER", cmdWifiTxPower, true);
}
