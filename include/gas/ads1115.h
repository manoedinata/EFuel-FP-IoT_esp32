#pragma once
#include <Arduino.h>

// ADS1115 16-bit ADC over Wire, which the caller must have started.
// Single-shot conversion of AIN<channel> (0-3) against GND at +-6.144 V full scale.
// False when the chip does not answer.
bool ads1115Read(uint8_t address, uint8_t channel, int16_t& raw);

// Volts per count at +-6.144 V full scale.
constexpr float kAds1115VoltsPerCount = 6.144f / 32768;
