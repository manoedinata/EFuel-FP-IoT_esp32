#pragma once
#include <BoardCommunication.h>

// PUMP requests. Contract: contracts/UART-Command.md.
void registerPumpCommands(BoardCommunication& commands);
void printPumpStatus();  // reply to ACTION_RESP PUMP
