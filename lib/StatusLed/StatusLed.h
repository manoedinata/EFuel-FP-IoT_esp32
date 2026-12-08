#pragma once
#include <Arduino.h>

// Built-in LED as status: on when ok, off otherwise.
class StatusLed {
 public:
  explicit StatusLed(uint8_t pin = LED_BUILTIN);
  void begin();
  void update(bool ok);

 private:
  uint8_t pin_;
};
