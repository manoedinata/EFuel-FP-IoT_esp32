#pragma once
#include <Arduino.h>

#include "gas/ads1115.h"

// Gas sensors on two ADS1115s, by board position:
//   1 MQ-2    ADS1 (I2C 0x48) AIN0
//   2 MQ-135  ADS1 AIN1
//   3 MQ-3    ADS1 AIN2
//   4 MQ-6    ADS1 AIN3
//   5 MQ-5    ADS2 (I2C 0x49) AIN0
void gasBegin();

// One fresh conversion each. False when the ADS1115 does not answer, which is also what happens
// when J1 has no 5 V: the ADS1115 runs from that rail, not from USB.
bool gasReadMq2(int16_t& raw);
bool gasReadMq3(int16_t& raw);
bool gasReadMq5(int16_t& raw);
bool gasReadMq6(int16_t& raw);
bool gasReadMq135(int16_t& raw);

// +-6.144 V full scale: the sensors swing up to 5 V, and every smaller range would clip.
inline float gasVolts(int16_t raw) { return raw * kAds1115VoltsPerCount; }
