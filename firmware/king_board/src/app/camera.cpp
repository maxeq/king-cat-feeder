#include "camera.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include "../clock.h"
#include "../config.h"
#include "../core/log.h"
#include "../drivers/grove.h"
#include "../logic/found.h"
#include "../logic/offline_gate.h"

static uint32_t askedAt = 0;  // when anyone last asked the camera for something (loop task)

static OfflineGate offline;  // loop task only, like askedAt

static void asked() { askedAt = millis(); }

void cameraRequestFrame() {
  asked();  // a view is watching: the background eye stays quiet either way
  // busy: aiRequestFrame() would drop it, so don't spend the offline try on it
  if (!aiBusy() && offline.allow(aiStatus().online, millis())) aiRequestFrame();
}
void cameraRequestInvoke() {
  asked();
  aiRequestInvoke();
}
void cameraRequestSnapshot() {
  asked();
  aiRequestSnapshot();
}
void cameraRequestScan() {
  asked();
  aiRequestScan();
}
bool cameraBusy() { return aiBusy(); }
AiStatus cameraStatus() { return aiStatus(); }
AiFrame cameraPin() { return aiPin(); }
void cameraRelease() { aiRelease(); }
uint32_t cameraStackFree() { return aiStackFree(); }

// --- Found: see camera.h. The bookkeeping is logic/found.h; here only the pictures. ---

static found::Ring ring;
static char* slots[FOUND_MAX];  // PSRAM, one per ring slot; all or none
static char* ownerImg = nullptr;
static size_t ownerLen = 0;
static bool foundOk = false;
static uint32_t frameSeen = 0;  // the latest frame already looked at
static bool watched = false;    // a watch was posted before
static uint32_t eyeAsked = 0;   // the latest inference's time when the last watch was posted
static int eyeFails = 0;        // watches in a row that brought no result

void cameraBegin() {
  foundOk = true;
  for (auto& s : slots)
    foundOk &=
        (s = (char*)heap_caps_malloc(FOUND_IMG_CAP + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)) != nullptr;
  foundOk &=
      (ownerImg = (char*)heap_caps_malloc(FOUND_IMG_CAP + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)) != nullptr;
  if (foundOk) return;
  for (auto& s : slots) {
    heap_caps_free(s);  // free(nullptr) is a no-op
    s = nullptr;
  }
  heap_caps_free(ownerImg);
  ownerImg = nullptr;
  warnf("camera: no PSRAM for the Found tab, it stays empty");
}

static void capture(uint32_t now) {  // the latest frame, if it shows a face and Found is due one
  AiFrame f = cameraPin();
  int slot = f.image ? ring.admit(now, f.result.best, (uint32_t)f.len) : -1;
  if (slot >= 0) {
    memcpy(slots[slot], f.image, f.len);
    slots[slot][f.len] = 0;
    sayf("camera: face %d%% -> Found #%lu", f.result.best, (unsigned long)ring.newest(0).id);
  }
  cameraRelease();
}

void cameraTick(uint32_t now) {
  // the background eye: when no view asks for frames, an inference every EYE_PERIOD_MS, and a
  // snapshot only when it finds a face and Found is due a frame. Offline or failing: back off.
  AiStatus st = aiStatus();
  if (!aiBusy()) {
    bool backOff = !st.online || eyeFails >= EYE_FAILS_TO_BACK_OFF;
    if (elapsed(now, askedAt) >= (backOff ? EYE_BACKOFF_MS : EYE_PERIOD_MS) &&
        offline.allow(st.online, now)) {
      if (watched) eyeFails = st.eyeAt == eyeAsked ? eyeFails + 1 : 0;  // no new inference since
      watched = true;
      askedAt = now;
      eyeAsked = st.eyeAt;
      aiRequestWatch(foundOk && ring.due(now));
    }
  }
  if (foundOk && st.at && st.at != frameSeen) {
    frameSeen = st.at;
    capture(now);
  }
  ring.expire(now);
}

int cameraFoundCount() { return ring.count(); }

FoundFrame cameraFound(int i, uint32_t now) {
  FoundFrame f;
  if (i < 0 || i >= ring.count()) return f;
  const found::Entry& e = ring.newest(i);
  f.id = e.id;
  f.ageS = elapsed(now, e.at) / 1000;
  f.score = e.score;
  f.img = slots[e.slot];
  f.len = e.len;
  return f;
}

bool cameraFoundTake(uint32_t id, bool mine) {
  uint32_t len = 0;
  for (int i = 0; i < ring.count(); i++)
    if (ring.newest(i).id == id) len = ring.newest(i).len;
  int slot = ring.take(id);
  if (slot < 0) return false;
  if (mine && ownerImg) {
    memcpy(ownerImg, slots[slot], len + 1);
    ownerLen = len;
  }
  return true;
}

FoundFrame cameraOwner() {
  FoundFrame f;
  if (ownerLen) {
    f.img = ownerImg;
    f.len = ownerLen;
  }
  return f;
}

void cameraOwnerForget() { ownerLen = 0; }
