#pragma once
#include <SerialCommand.h>
#include <WifiManager.h>

// WiFi requests. Contract: contracts/UART-Command.md.
void registerWifiCommands(SerialCommand& commands, WifiManager& wifi);
void printWifiStatus();  // reply to STATUS WIFI
