#include <Wire.h>
#include "LcdI2C.h"

void LcdI2C::expanderWrite(uint8_t v) {
  Wire.beginTransmission(addr_);
  Wire.write((uint8_t)(v | backlight_));
  Wire.endTransmission();
}

void LcdI2C::pulseEnable(uint8_t v) {
  expanderWrite(v | 0x04);              // EN high
  delayMicroseconds(1);
  expanderWrite(v & (uint8_t)~0x04);    // EN low
  delayMicroseconds(50);
}

void LcdI2C::write4bits(uint8_t v) {
  expanderWrite(v);
  pulseEnable(v);
}

void LcdI2C::send(uint8_t value, uint8_t mode) {
  write4bits((uint8_t)((value & 0xF0) | mode));
  write4bits((uint8_t)(((value << 4) & 0xF0) | mode));
}

void LcdI2C::begin() {
  Wire.begin();
  delay(50);
  expanderWrite(0x00);
  delay(20);
  // HD44780 4-bit initialisation sequence (datasheet figure 24).
  write4bits(0x30); delay(5);
  write4bits(0x30); delay(5);
  write4bits(0x30); delay(2);
  write4bits(0x20); delay(1);
  command(0x28);   // 4-bit, 2 lines, 5x8 dots
  command(0x08);   // display off
  command(0x01);   // clear
  delay(2);
  command(0x06);   // entry mode: left to right, no shift
  command(0x0C);   // display on, cursor off, blink off
  backlight_ = 0x08;
}

void LcdI2C::clear() {
  command(0x01);
  delay(2);
}

void LcdI2C::setCursor(uint8_t col, uint8_t row) {
  static const uint8_t kRowOffsets[2] = {0x00, 0x40};
  uint8_t r = row > 1 ? 1 : row;
  command((uint8_t)(0x80 | (kRowOffsets[r] + col)));
}

void LcdI2C::print(const char* text) {
  while (*text) send((uint8_t)*text++, 0x01);
}
