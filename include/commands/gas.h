#pragma once
#include <SerialCommand.h>

// MQ3 and MQ135 requests. Contract: contracts/UART-Command.md.
void registerGasCommands(SerialCommand& commands);
