// Minimal TM1637 4-digit 7-segment display driver (bit-banged, no external library needed).
// Segment bit order matches the chip: bit0=a ... bit5=f, bit6=g, bit7=dp (active high).
#pragma once
#include <Arduino.h>

class Tm1637 {
public:
  Tm1637(uint8_t clkPin, uint8_t dioPin) : clk_(clkPin), dio_(dioPin) {}

  void begin();
  void setBrightness(uint8_t level);     // 0 (off) .. 7 (brightest)
  void showRaw(const uint8_t digits[4]);
  void showNumber4(uint16_t value);      // 0000..9999, leading zeros kept
  void clear();

private:
  void start();
  void stop();
  bool writeByte(uint8_t data);
  static uint8_t encodeDigit(uint8_t d);

  uint8_t clk_;
  uint8_t dio_;
  uint8_t brightness_ = 2;
};
