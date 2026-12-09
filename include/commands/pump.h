#pragma once
#include <SerialCommand.h>

// PUMP requests. Contract: contracts/UART-Command.md.
void registerPumpCommands(SerialCommand& commands);
void printPumpStatus();  // reply to ACTION_RESP PUMP
