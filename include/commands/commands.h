#pragma once
#include <BoardCommunication.h>

#include "wifi/WifiManager.h"

// Registers every UART command the firmware understands. Contract: contracts/UART-Command.md.
void registerCommands(BoardCommunication& commands, WifiManager& wifi);

// One ACTION_ACK line: OK when the request was carried out, ERROR when it was rejected.
void ack(const char* name, bool ok);
