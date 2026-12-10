#pragma once
#include <BoardCommunication.h>

// MQ, MQ2, MQ3, MQ5, MQ6 and MQ135 requests. Contract: contracts/UART-Command.md.
void registerGasCommands(BoardCommunication& commands);
