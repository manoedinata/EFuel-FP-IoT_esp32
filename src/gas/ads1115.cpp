#include "gas/ads1115.h"

#include <Wire.h>

bool ads1115Read(uint8_t address, uint8_t channel, int16_t& raw) {
  const uint16_t config = 0x8000                    // OS: start a conversion
                          | (0x4 + channel) << 12  // MUX: AINx vs GND
                          | 0x0 << 9               // PGA: +-6.144 V
                          | 0x0100                 // MODE: single-shot
                          | 0x4 << 5               // DR: 128 SPS
                          | 0x0003;                // comparator off
  Wire.beginTransmission(address);
  Wire.write(0x01);  // config register
  Wire.write(config >> 8);
  Wire.write(config & 0xFF);
  if (Wire.endTransmission() != 0) return false;

  // One conversion at 128 SPS takes about 8 ms; OS reads 1 again once it is done.
  for (uint32_t start = millis();;) {
    if (millis() - start > 20) return false;
    Wire.beginTransmission(address);
    Wire.write(0x01);
    if (Wire.endTransmission() != 0 || Wire.requestFrom(address, (uint8_t)2) != 2) return false;
    if (Wire.read() & 0x80) {
      Wire.read();
      break;
    }
    Wire.read();
  }

  Wire.beginTransmission(address);
  Wire.write(0x00);  // conversion register
  if (Wire.endTransmission() != 0 || Wire.requestFrom(address, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read();  // two statements: operand order of | is unspecified
  raw = (int16_t)(hi << 8 | Wire.read());
  return true;
}
