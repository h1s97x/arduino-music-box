// Minimal HD44780 16x2 LCD driver over a PCF8574 I2C backpack (no external library needed).
// PCF8574 wiring: P0=RS, P1=RW, P2=EN, P3=Backlight, P4..P7=D4..D7.
#pragma once
#include <Arduino.h>

class LcdI2C {
public:
  explicit LcdI2C(uint8_t addr) : addr_(addr) {}

  void begin();
  void clear();
  void setCursor(uint8_t col, uint8_t row);
  void print(const char* text);
  void write(uint8_t value) { send(value, 0x01); }

private:
  void expanderWrite(uint8_t v);
  void pulseEnable(uint8_t v);
  void write4bits(uint8_t v);
  void send(uint8_t value, uint8_t mode);
  void command(uint8_t c) { send(c, 0x00); }

  uint8_t addr_;
  uint8_t backlight_ = 0x08;
};
