// Debounced button with click and long-press events (active LOW, internal pull-up).
#pragma once
#include <Arduino.h>
#include "Config.h"

class Button {
public:
  explicit Button(uint8_t pin) : pin_(pin) {}

  void begin() {
    pinMode(pin_, INPUT_PULLUP);
    rawLast_ = true;
    stable_ = true;
    rawChangeMs_ = 0;
    pressMs_ = 0;
    longFired_ = false;
    clickPending_ = false;
    longPending_ = false;
  }

  void update(uint32_t now) {
    bool raw = digitalRead(pin_) == HIGH;   // true = released
    if (raw != rawLast_) {
      rawLast_ = raw;
      rawChangeMs_ = now;
    }
    if ((uint32_t)(now - rawChangeMs_) >= DEBOUNCE_MS && raw != stable_) {
      stable_ = raw;
      if (!stable_) {
        // pressed
        pressMs_ = now;
        longFired_ = false;
      } else {
        // released
        if (!longFired_) clickPending_ = true;
      }
    }
    if (!stable_ && !longFired_ && (uint32_t)(now - pressMs_) >= LONG_PRESS_MS) {
      longFired_ = true;
      longPending_ = true;
    }
  }

  bool takeClick() {
    bool v = clickPending_;
    clickPending_ = false;
    return v;
  }

  bool takeLongPress() {
    bool v = longPending_;
    longPending_ = false;
    return v;
  }

private:
  uint8_t pin_;
  bool rawLast_ = true;
  bool stable_ = true;
  uint32_t rawChangeMs_ = 0;
  uint32_t pressMs_ = 0;
  bool longFired_ = false;
  bool clickPending_ = false;
  bool longPending_ = false;
};
