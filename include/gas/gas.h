#pragma once
#include <Arduino.h>

#include "gas/ads1115.h"

// Gas sensors on ADS1115 ADS1 (I2C 0x48). Sensor 2 (MQ-135) is on AIN1, sensor 3 (MQ-3) on AIN2.
void gasBegin();

// One fresh conversion each. False when the ADS1115 does not answer, which is also what happens
// when J1 has no 5 V: the ADS1115 runs from that rail, not from USB.
bool gasReadMq3(int16_t& raw);
bool gasReadMq135(int16_t& raw);

// +-6.144 V full scale: the sensors swing up to 5 V, and every smaller range would clip.
inline float gasVolts(int16_t raw) { return raw * kAds1115VoltsPerCount; }
