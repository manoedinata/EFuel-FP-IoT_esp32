#pragma once

// Water pump on relay K1 (GPIO10), contact J3 COM/NO. Off at boot.
void pumpBegin();
void pumpSet(bool on);
bool pumpIsOn();  // what was last commanded, not a measurement
