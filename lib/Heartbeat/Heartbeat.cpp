#include "Heartbeat.h"

void Heartbeat::update() {
  uint32_t now = millis();
  if (started_ && now - last_ < intervalMs_) return;
  started_ = true;
  last_ = now;
  out_.printf("EVENT HEARTBEAT %lu\n", (unsigned long)now);
}
