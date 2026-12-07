#pragma once
#include <Arduino.h>

// Prints "EVENT HEARTBEAT <uptime_ms>" every intervalMs so the host can tell the board is alive.
// Uptime going backwards means the board rebooted.
class Heartbeat {
 public:
  explicit Heartbeat(Print& out, uint32_t intervalMs = 1000) : out_(out), intervalMs_(intervalMs) {}
  void update();  // call every loop

 private:
  Print& out_;
  uint32_t intervalMs_;
  uint32_t last_ = 0;
  bool started_ = false;
};
