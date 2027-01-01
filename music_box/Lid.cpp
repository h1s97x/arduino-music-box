#include "Lid.h"

void Lid::begin(uint8_t pin) {
  pin_ = pin;
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, LOW);
  angle_ = SERVO_LID_CLOSED;
  lastPulseMs_ = millis();
  started_ = true;
}

// SG90-style micro servo: 0.5 ms = 0 deg, 2.5 ms = 180 deg (1 ms per 90 deg).
uint16_t Lid::pulseUs(uint8_t angle) {
  return (uint16_t)(500UL + (uint32_t)angle * 2000UL / 180UL);
}

void Lid::update(uint32_t now, bool playing, uint16_t beatPhaseMs, uint16_t beatMs) {
  if (!started_) return;

  uint8_t target = SERVO_LID_CLOSED;
  if (playing && beatMs > 0) {
    // Triangle wave, one swing per beat; cheap and still looks mechanical.
    float phase = (float)beatPhaseMs / (float)beatMs;          // 0..1
    float tri = phase < 0.25f ? phase * 4.0f
              : phase < 0.75f ? 2.0f - phase * 4.0f
                              : phase * 4.0f - 4.0f;
    target = (uint8_t)((float)SERVO_LID_BASE + tri * (float)SERVO_LID_SWING + 0.5f);
    if (target < SERVO_LID_BASE - SERVO_LID_SWING) target = SERVO_LID_BASE - SERVO_LID_SWING;
    if (target > SERVO_LID_BASE + SERVO_LID_SWING) target = SERVO_LID_BASE + SERVO_LID_SWING;
  }
  angle_ = target;

  if ((uint32_t)(now - lastPulseMs_) < SERVO_PERIOD_MS) return;
  lastPulseMs_ = now;   // if the loop was delayed, skip missed frames instead of bursting
  digitalWrite(pin_, HIGH);
  delayMicroseconds(pulseUs(angle_));
  digitalWrite(pin_, LOW);
}
