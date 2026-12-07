#include "found.h"
#include "../clock.h"

namespace found {

bool Ring::due(uint32_t now) const { return !any_ || elapsed(now, last_) >= FOUND_EVERY_MS; }

void Ring::removeAt(int i) {
  for (int k = i + 1; k < n_; k++)
    e_[k - 1] = e_[k];
  n_--;
}

int Ring::admit(uint32_t now, int score, uint32_t len) {
  if (!due(now) || score < FACE_MIN_PCT || !len || len > FOUND_IMG_CAP) return -1;
  if (n_ == FOUND_MAX) removeAt(0);  // newest replaces oldest
  bool used[FOUND_MAX] = {};
  for (int i = 0; i < n_; i++)
    used[e_[i].slot] = true;
  int slot = 0;
  while (used[slot])
    slot++;  // n_ < FOUND_MAX here, so one is free
  Entry& e = e_[n_++];
  e.id = nextId_++;
  e.at = now;
  e.score = score;
  e.len = len;
  e.slot = slot;
  last_ = now;
  any_ = true;
  return slot;
}

void Ring::expire(uint32_t now) {
  while (n_ && elapsed(now, e_[0].at) >= FOUND_KEEP_MS)
    removeAt(0);
}

int Ring::take(uint32_t id) {
  for (int i = 0; i < n_; i++)
    if (e_[i].id == id) {
      int slot = e_[i].slot;
      removeAt(i);
      return slot;
    }
  return -1;
}

}  // namespace found
