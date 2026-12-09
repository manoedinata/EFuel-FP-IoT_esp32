#include "gas/gas.h"

#include <Wire.h>

#include "gas/ads1115.h"

// ADS1 sits on GPIO6 SDA / GPIO7 SCL, behind level shifter Q1/Q2.
static const uint8_t kAds1 = 0x48;
static const uint8_t kSdaPin = 6;
static const uint8_t kSclPin = 7;
static const uint8_t kMq135Channel = 1;
static const uint8_t kMq3Channel = 2;

void gasBegin() {
  Wire.begin(kSdaPin, kSclPin);
  Wire.setClock(100000);
}

bool gasReadMq3(int16_t& raw) { return ads1115Read(kAds1, kMq3Channel, raw); }
bool gasReadMq135(int16_t& raw) { return ads1115Read(kAds1, kMq135Channel, raw); }
