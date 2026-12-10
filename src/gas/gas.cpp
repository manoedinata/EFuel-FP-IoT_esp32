#include "gas/gas.h"

#include <Wire.h>

#include "gas/ads1115.h"

// Both chips sit on GPIO6 SDA / GPIO7 SCL, behind level shifter Q1/Q2.
static const uint8_t kAds1 = 0x48;
static const uint8_t kAds2 = 0x49;
static const uint8_t kSdaPin = 6;
static const uint8_t kSclPin = 7;
// On ADS1.
static const uint8_t kMq2Channel = 0;
static const uint8_t kMq135Channel = 1;
static const uint8_t kMq3Channel = 2;
static const uint8_t kMq6Channel = 3;
// On ADS2.
static const uint8_t kMq5Channel = 0;

void gasBegin() {
  Wire.begin(kSdaPin, kSclPin);
  Wire.setClock(100000);
}

bool gasReadMq2(int16_t& raw) { return ads1115Read(kAds1, kMq2Channel, raw); }
bool gasReadMq3(int16_t& raw) { return ads1115Read(kAds1, kMq3Channel, raw); }
bool gasReadMq5(int16_t& raw) { return ads1115Read(kAds2, kMq5Channel, raw); }
bool gasReadMq6(int16_t& raw) { return ads1115Read(kAds1, kMq6Channel, raw); }
bool gasReadMq135(int16_t& raw) { return ads1115Read(kAds1, kMq135Channel, raw); }
