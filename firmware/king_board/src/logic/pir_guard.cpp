#include "pir_guard.h"

bool PirGuard::step(bool level, uint32_t now, bool count) {
  // a quiet window forgets every stamp, every tick: so no stamp ever gets old enough for
  // millis() to wrap past it and make it look recent again (49.7 days)
  int newest = (head_ + PIR_NOISY_EDGES - 1) % PIR_NOISY_EDGES;
  if (filled_ && (uint32_t)(now - at_[newest]) >= PIR_NOISY_WINDOW_MS) filled_ = 0;
  bool edge = level != last_;
  last_ = level;  // tracked while not counting too, so the end of a blind spell isn't an edge
  if (noisy_ || !edge || !count) return false;
  at_[head_] = now;
  head_ = (head_ + 1) % PIR_NOISY_EDGES;  // now the oldest of the last PIR_NOISY_EDGES edges
  if (filled_ < PIR_NOISY_EDGES) filled_++;
  // every stamp is under a window plus 19 gaps old, so the plain unsigned difference is right
  // (elapsed() would read a gap past 2^31 ms as zero)
  if (filled_ < PIR_NOISY_EDGES || (uint32_t)(now - at_[head_]) >= PIR_NOISY_WINDOW_MS) return false;
  noisy_ = true;
  return true;
}
