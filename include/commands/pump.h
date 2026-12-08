#pragma once
#include <SerialCommand.h>

// Water pump on relay K1 (GPIO10). Contract: contracts/UART-Command.md.
void registerPumpCommands(SerialCommand& commands);
void printPumpStatus();  // reply to ACTION_RESP PUMP
