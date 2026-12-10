#include "commands/commands.h"

#include "board.h"
#include "commands/gas.h"
#include "commands/pump.h"
#include "commands/wifi.h"

// UART request/response contract: contracts/UART-Command.md. Update it with every change here.

void ack(const char* name, bool ok) {
  board.printf("ACTION_ACK %s %s\n", name, ok ? "OK" : "ERROR");
}

// `ACTION_RESP <name>` is the host asking for that action's latest state. The state goes out
// as an EVENT line, which is its own acknowledgement.
static void cmdActionResp(const String& args) {
  if (args == "WIFI_CONNECT")
    printWifiStatus();
  else if (args == "WIFI_SCAN")
    printWifiScan();
  else if (args == "WIFI_TXPOWER")
    printWifiTxPower();
  else if (args == "PUMP")
    printPumpStatus();
  else
    ack("ACTION_RESP", false);  // a state we do not keep; the answer is its own ack
}

void registerCommands(BoardCommunication& commands, WifiManager& wifi) {
  registerWifiCommands(commands, wifi);
  registerPumpCommands(commands);
  registerGasCommands(commands);
  commands.on("ACTION_RESP", cmdActionResp);
}
