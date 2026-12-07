#pragma once
#include <Arduino.h>

// Built-in LED as status: solid when ok, blinking otherwise.
class StatusLed {
 public:
  explicit StatusLed(uint8_t pin = LED_BUILTIN, uint32_t blinkMs = 500);
  void begin();
  void update(bool ok);

 private:
  uint8_t pin_;
  uint32_t blinkMs_;
};
