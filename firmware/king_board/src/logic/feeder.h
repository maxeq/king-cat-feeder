#pragma once
#include <stdint.h>
#include "dose.h"
#include "messages.h"
#include "pir_guard.h"

// The feeder's state machine. Pure C++: it reads a snapshot of the inputs each
// control tick and returns commands. It never touches hardware, so it can be
// tested on a PC.
//
//   button, door closed  -> dose (weighed with a scale, timed without), then open the door
//   button while dosing  -> cancel the dose
//   button, door open    -> close the door
//   auto mode            -> PIR motion opens the door, lights up and pulses the rotor; quiet closes
//   owner marked, a face -> open the door; 20 s with no face, no PIR and a still tray -> close it
//   otherwise            -> the light follows motion, unless it is set to "always on"
namespace feeder {

enum class Alarm { None, NoFood, ScaleFault, SlowFlow };
enum class Door { None, Open, Close, CloseAndRelease };
enum class Light { None, On, Off };
enum class Indicator { None, On, Off, Blink };
enum class FaceDoor { Idle, Watching, Closing };  // the door a face opened: watched, then closed

struct Inputs {
  uint32_t now = 0;
  bool buttonPressed = false;  // debounced press edge
  bool pirReady = false;       // false during the sensor's warm-up
  bool pir = false;
  bool doorClosed = true;
  bool doorMoving = false;
  bool scaleOk = false;
  float grams = 0;
  dose::Sample sample;  // fresh reading this tick, if any
  bool owner = false;   // the owner marked a face as theirs: a face opens the door
  uint32_t eyeAt = 0;   // when the camera finished its latest inference, 0 = never
  int eyeBest = 0;      // that inference's best confidence, %
};

struct Outputs {
  int rotorUs = -1;  // -1 = the FSM doesn't drive the rotor this tick
  Door door = Door::None;
  Light light = Light::None;
  Indicator indicator = Indicator::None;
  Messages log;
};

class Fsm {
 public:
  Outputs step(const Inputs& raw);

  void setAuto(bool on) {
    auto_ = on;
    lightOffAt_ = 0;  // only polled in the other mode: don't leave it to go stale there
  }
  void stopPulse() { pulseUntil_ = 0; }  // a manual stop or auto off ends an auto pulse
  void abort();                          // before OTA: drop a dose and a pulse at once, no result
  bool autoMode() const { return auto_; }
  void setLightAlways(bool on, uint32_t now);
  bool dosing() const { return dose_.running(); }
  float dispensed() const { return dose_.dispensed(); }
  bool pirMotion() const { return pirLast_; }
  bool pirNoisy() const { return pirGuard_.noisy(); }  // latched: the PIR is ignored
  void pirRearm() { pirGuard_.rearm(); }               // a person checked the sensor
  bool catOnTray() const { return dose_.catOnTray(); }
  Alarm alarm() const { return alarm_; }
  bool doorByFace() const { return face_ != FaceDoor::Idle; }

 private:
  void onDoseDone(dose::Result r, Outputs& o);
  void faceDoor(const Inputs& in, Outputs& o);
  void faceOpen(const Inputs& in, Outputs& o, const char* why);
  void pirCheck(Inputs& in, Outputs& o);

  dose::Controller dose_;
  PirGuard pirGuard_;
  bool auto_ = true, lightAlways_ = false, pirLast_ = false, timedDose_ = false;
  uint32_t pulseUntil_ = 0, blindUntil_ = 0, lightOffAt_ = 0;
  Alarm alarm_ = Alarm::None;
  // face -> door: the door this opened, and the evidence that someone is still there
  FaceDoor face_ = FaceDoor::Idle;
  bool resync_ = false;  // after abort(): restart the quiet time, ignore what the camera saw meanwhile
  uint32_t eyeLast_ = 0, openedAt_ = 0, presentAt_ = 0;
  float gramsRef_ = 0;
};

const char* alarmText(Alarm a);

}  // namespace feeder
