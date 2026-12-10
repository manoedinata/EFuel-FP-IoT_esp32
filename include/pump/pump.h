#pragma once
#include <stdint.h>

// Air pump on relay K1 (GPIO10), contact J3 COM/NO. Off at boot.
void pumpBegin();
// With seconds above 0 the pump turns itself off again after that long.
void pumpSet(bool on, uint32_t seconds = 0);
bool pumpIsOn();  // what was last commanded, not a measurement
