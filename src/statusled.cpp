#include "statusled.h"

StatusLed::StatusLed(uint8_t pin) : pin_(pin) {}

void StatusLed::begin() {
  digitalWrite(pin_, HIGH);  // off before the pin becomes an output
  pinMode(pin_, OUTPUT);
}

void StatusLed::update(bool ok) { digitalWrite(pin_, !ok); }
