#pragma once
#include <stdint.h>
#include "../types.h"

// The camera as the network layer sees it: requests that queue a job on the i2c worker,
// and the latest result. Nothing here touches the bus, and every call returns at once,
// like controlSend() and controlStatus(). The network layer includes this, never the driver.
void cameraRequestFrame();     // snapshot + inference; skipped if one is already pending
void cameraRequestInvoke();    // inference only (console 'v')
void cameraRequestSnapshot();  // snapshot only (console 'S')
void cameraRequestScan();      // I2C scan (console 'g')
bool cameraBusy();
AiStatus cameraStatus();  // when the latest frame was taken, and whether the camera answers
AiFrame cameraPin();      // the latest frame, held until cameraRelease(): stream it, then release
void cameraRelease();
uint32_t cameraStackFree();  // the i2c worker's smallest free stack, bytes

// The Found tab (test mode, see FACE_MIN_PCT): frames in which the camera saw a face, kept in
// PSRAM for a day, at most FOUND_MAX of them, newest replacing oldest. The owner marks one as
// theirs; its picture is kept in RAM only (a reboot keeps the mark, Key::Owner, not the photo).
// The loop task owns all of it: cameraTick(), the web and the console run there, so no lock.
void cameraBegin();             // setup, after groveBegin(): the Found slots
void cameraTick(uint32_t now);  // loop task: the background eye, Found capture and expiry

struct FoundFrame {
  uint32_t id = 0, ageS = 0;
  int score = 0;
  const char* img = nullptr;  // base64 jpeg, valid until the next cameraTick()
  size_t len = 0;
};
int cameraFoundCount();
FoundFrame cameraFound(int i, uint32_t now);   // 0 = newest
bool cameraFoundTake(uint32_t id, bool mine);  // drop it; mine: keep it as the owner's picture
FoundFrame cameraOwner();                      // img = nullptr if there is none
void cameraOwnerForget();
