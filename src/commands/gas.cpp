#include "commands/gas.h"

#include <Wire.h>

#include "commands.h"

// ADS1 is an ADS1115 at 0x48 on GPIO6 SDA / GPIO7 SCL, behind level shifter Q1/Q2.
// Sensor 2 (MQ-135) is on AIN1, sensor 3 (MQ-3) on AIN2.
static const uint8_t kAds1 = 0x48;
static const uint8_t kSdaPin = 6;
static const uint8_t kSclPin = 7;
static const uint8_t kMq135Channel = 1;
static const uint8_t kMq3Channel = 2;

// +-6.144 V full scale: the sensors swing up to 5 V, and every smaller range would clip.
static const float kVoltsPerCount = 6.144f / 32768;

// Single-shot conversion of AINx against GND. False when the ADS1115 does not answer, which
// is also what happens when J1 has no 5 V: the ADS1115 runs from that rail, not from USB.
static bool readAds1(uint8_t channel, int16_t& raw) {
  const uint16_t config = 0x8000                    // OS: start a conversion
                          | (0x4 + channel) << 12  // MUX: AINx vs GND
                          | 0x0 << 9               // PGA: +-6.144 V
                          | 0x0100                 // MODE: single-shot
                          | 0x4 << 5               // DR: 128 SPS
                          | 0x0003;                // comparator off
  Wire.beginTransmission(kAds1);
  Wire.write(0x01);  // config register
  Wire.write(config >> 8);
  Wire.write(config & 0xFF);
  if (Wire.endTransmission() != 0) return false;

  // One conversion at 128 SPS takes about 8 ms; OS reads 1 again once it is done.
  for (uint32_t start = millis();;) {
    if (millis() - start > 20) return false;
    Wire.beginTransmission(kAds1);
    Wire.write(0x01);
    if (Wire.endTransmission() != 0 || Wire.requestFrom(kAds1, (uint8_t)2) != 2) return false;
    if (Wire.read() & 0x80) {
      Wire.read();
      break;
    }
    Wire.read();
  }

  Wire.beginTransmission(kAds1);
  Wire.write(0x00);  // conversion register
  if (Wire.endTransmission() != 0 || Wire.requestFrom(kAds1, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read();  // two statements: operand order of | is unspecified
  raw = (int16_t)(hi << 8 | Wire.read());
  return true;
}

static void printGas(const char* name, uint8_t channel) {
  int16_t raw;
  if (!readAds1(channel, raw)) {
    ack(name, false);
    return;
  }
  Serial.printf("EVENT %s %d %.3f\n", name, raw, raw * kVoltsPerCount);
}

static void cmdMq3(const String&) { printGas("MQ3", kMq3Channel); }
static void cmdMq135(const String&) { printGas("MQ135", kMq135Channel); }

void registerGasCommands(SerialCommand& commands) {
  Wire.begin(kSdaPin, kSclPin);
  Wire.setClock(100000);
  commands.on("MQ3", cmdMq3);
  commands.on("MQ135", cmdMq135);
}
