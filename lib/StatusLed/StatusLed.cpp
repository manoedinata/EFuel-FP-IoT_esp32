#include "StatusLed.h"

StatusLed::StatusLed(uint8_t pin) : pin_(pin) {}

void StatusLed::begin() { pinMode(pin_, OUTPUT); }

void StatusLed::update(bool ok) { digitalWrite(pin_, ok); }
