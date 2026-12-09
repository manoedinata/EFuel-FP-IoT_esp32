#pragma once
#include <SerialCommand.h>

#include "wifi/WifiManager.h"

// WiFi requests. Contract: contracts/UART-Command.md.
void registerWifiCommands(SerialCommand& commands, WifiManager& wifi);
void printWifiStatus();   // reply to ACTION_RESP WIFI_CONNECT
void printWifiScan();     // reply to ACTION_RESP WIFI_SCAN
void printWifiTxPower();  // reply to ACTION_RESP WIFI_TXPOWER
