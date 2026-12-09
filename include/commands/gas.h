#pragma once
#include <SerialCommand.h>

// Gas sensors on ADS1115 ADS1 (I2C 0x48). Contract: contracts/UART-Command.md.
void registerGasCommands(SerialCommand& commands);
