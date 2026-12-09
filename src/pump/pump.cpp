#include "pump/pump.h"

#include <Arduino.h>

// GPIO10 drives NPN Q3, which switches relay K1 coil: HIGH = relay closed = pump on.
static const uint8_t kRelayPin = 10;

static bool pumpOn = false;

void pumpBegin() {
  digitalWrite(kRelayPin, LOW);  // set the level first so the pin never goes HIGH at boot
  pinMode(kRelayPin, OUTPUT);
}

void pumpSet(bool on) {
  pumpOn = on;
  digitalWrite(kRelayPin, on ? HIGH : LOW);
}

bool pumpIsOn() { return pumpOn; }
