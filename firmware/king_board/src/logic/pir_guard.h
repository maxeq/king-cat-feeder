#pragma once
#include <stdint.h>
#include "../config.h"

// A plausibility check on the PIR line, latched like a circuit breaker.
// A real HC-SR501 can't switch faster than about once in two seconds: after a detection its
// output holds, then it blocks. Many edges in a short window mean the line floats or picks up
// noise (bench 07.12: the module lost its power and the input flipped ~100 times a second,
// which kept the light on, flooded the log and would have kept a face-opened door open).
// Once tripped, the PIR is ignored until a person checks it and re-arms it (console P, or a
// reboot). There is no automatic retry: a dead sensor says "check the PIR" once, not forever.
class PirGuard {
 public:
  // every tick (it also ages the window); count = the sensor is meant to be read now (warmed up, not blinded
  // by the rotor). True on the tick it trips.
  bool step(bool level, uint32_t now, bool count);
  bool noisy() const { return noisy_; }
  void rearm() {
    noisy_ = false;
    filled_ = 0;
  }

 private:
  // a sliding window: the times of the last PIR_NOISY_EDGES counted edges, oldest at head_
  uint32_t at_[PIR_NOISY_EDGES] = {};
  int head_ = 0, filled_ = 0;
  bool last_ = false, noisy_ = false;
};
