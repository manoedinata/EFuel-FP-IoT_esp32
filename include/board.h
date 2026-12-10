#pragma once
#include <BoardCommunication.h>

// Print every reply here, not to Serial: it reaches the UART and the MQTT broker alike.
extern BoardCommunication board;  // defined in main.cpp
