#include "StatusLed.h"

StatusLed::StatusLed(uint8_t pin, uint32_t blinkMs) : pin_(pin), blinkMs_(blinkMs) {}

void StatusLed::begin() { pinMode(pin_, OUTPUT); }

void StatusLed::update(bool ok) {
  digitalWrite(pin_, ok || (millis() / blinkMs_) % 2);
}
