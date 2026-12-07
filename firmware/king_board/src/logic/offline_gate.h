#pragma once
#include <stdint.h>
#include "../config.h"

// An offline camera is tried at most once per EYE_BACKOFF_MS, whoever asks: a camera view's
// frame request or the background eye. Every try on a dead bus runs a bus recovery and logs it
// (bench 07.12: with the camera cable off and the Camera tab open, one recovery a second).
// Online, everything passes. Pure, so it runs in the host tests.
class OfflineGate {
 public:
  bool allow(bool online, uint32_t now) {
    if (online) {
      tried_ = false;
      return true;
    }
    if (tried_ && (uint32_t)(now - triedAt_) < EYE_BACKOFF_MS) return false;
    tried_ = true;
    triedAt_ = now;
    return true;
  }

 private:
  bool tried_ = false;
  uint32_t triedAt_ = 0;  // the last try while offline
};
