// Servo "music box lid / crank" driven by a software-timed pulse (no Servo library needed).
// While the melody plays the lid opens and swings once per beat; when paused it closes.
#pragma once
#include <Arduino.h>
#include "Config.h"

class Lid {
public:
  void begin(uint8_t pin);
  void update(uint32_t now, bool playing, uint16_t beatPhaseMs, uint16_t beatMs);
  uint8_t angle() const { return angle_; }

private:
  static uint16_t pulseUs(uint8_t angle);

  uint8_t pin_ = PIN_SERVO;
  uint8_t angle_ = 0;
  uint32_t lastPulseMs_ = 0;
  bool started_ = false;
};
