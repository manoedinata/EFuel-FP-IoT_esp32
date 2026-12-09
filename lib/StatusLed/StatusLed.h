#pragma once
#include <Arduino.h>

// Built-in LED as status: on when ok, off otherwise.
// This board has a plain blue LED on GPIO8, wired active LOW, so LOW is on. The esp32c3
// variant header maps LED_BUILTIN to a WS2812 on the same pin; writing through that encoder
// held the line low enough to keep this LED lit whatever value we wrote, so the pin is driven
// directly here instead.
class StatusLed {
 public:
  explicit StatusLed(uint8_t pin = 8);
  void begin();
  void update(bool ok);

 private:
  uint8_t pin_;
};
