#pragma once
#include <SerialCommand.h>
#include <WifiManager.h>

// Registers every UART command the firmware understands. Contract: contracts/UART-Command.md.
void registerCommands(SerialCommand& commands, WifiManager& wifi);
