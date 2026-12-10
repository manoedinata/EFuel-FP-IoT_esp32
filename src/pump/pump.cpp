#include "pump/pump.h"

#include <Arduino.h>
#include <Ticker.h>

// GPIO10 drives NPN Q3, which switches relay K1 coil: HIGH = relay closed = pump on.
static const uint8_t kRelayPin = 10;

static volatile bool pumpOn = false;  // the timer task writes it too
// A timer, not a check in loop(): it must stop the pump even when loop() is stuck.
static Ticker offTimer;

void pumpBegin() {
  digitalWrite(kRelayPin, LOW);  // set the level first so the pin never goes HIGH at boot
  pinMode(kRelayPin, OUTPUT);
}

static void drive(bool on) {
  pumpOn = on;
  digitalWrite(kRelayPin, on ? HIGH : LOW);
}

void pumpSet(bool on, uint32_t seconds) {
  offTimer.detach();  // a limit from an earlier request no longer applies
  drive(on);
  if (on && seconds > 0) offTimer.once(seconds, [] { drive(false); });
}

bool pumpIsOn() { return pumpOn; }
