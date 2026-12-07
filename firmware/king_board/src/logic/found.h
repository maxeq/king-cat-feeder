#pragma once
#include <stdint.h>
#include "../config.h"

// The Found tab's bookkeeping, without the pictures: which frames are kept, in which slot,
// for how long. Pure C++, so the host tests run it; app/camera.cpp owns the PSRAM slots
// (one per entry) and copies a frame into the slot admit() hands out.
//   at most FOUND_MAX frames, the newest replacing the oldest
//   at most one new frame per FOUND_EVERY_MS, only faces (>= FACE_MIN_PCT) that fit a slot
//   each kept for FOUND_KEEP_MS
namespace found {

struct Entry {
  uint32_t id = 0, at = 0;  // at = when it was admitted
  int score = 0;
  uint32_t len = 0;
  int slot = -1;
};

class Ring {
 public:
  bool due(uint32_t now) const;  // a new frame would be taken now
  // a frame arrived: the slot to copy it into, or -1 if it isn't taken (not due, no face, too big)
  int admit(uint32_t now, int score, uint32_t len);
  void expire(uint32_t now);  // drops frames older than FOUND_KEEP_MS
  int take(uint32_t id);      // drops it; its slot (still holding the picture), or -1
  int count() const { return n_; }
  const Entry& newest(int i) const { return e_[n_ - 1 - i]; }  // 0 <= i < count()

 private:
  void removeAt(int i);

  Entry e_[FOUND_MAX];  // [0, n_) oldest first
  int n_ = 0;
  uint32_t nextId_ = 1, last_ = 0;  // last_ = when the last frame was taken
  bool any_ = false;                // a frame was ever taken
};

}  // namespace found
