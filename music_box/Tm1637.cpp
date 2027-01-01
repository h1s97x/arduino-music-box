#include "Tm1637.h"

static const uint8_t kDigitToSeg[10] = {
  0x3F, // 0
  0x06, // 1
  0x5B, // 2
  0x4F, // 3
  0x66, // 4
  0x6D, // 5
  0x7D, // 6
  0x07, // 7
  0x7F, // 8
  0x6F  // 9
};

void Tm1637::begin() {
  pinMode(clk_, OUTPUT);
  pinMode(dio_, OUTPUT);
  digitalWrite(clk_, HIGH);
  digitalWrite(dio_, HIGH);
  clear();
  setBrightness(2);
}

void Tm1637::start() {
  digitalWrite(dio_, LOW);
  delayMicroseconds(5);
}

void Tm1637::stop() {
  digitalWrite(dio_, LOW);
  delayMicroseconds(5);
  digitalWrite(clk_, HIGH);
  delayMicroseconds(5);
  digitalWrite(dio_, HIGH);
  delayMicroseconds(5);
}

bool Tm1637::writeByte(uint8_t data) {
  for (uint8_t i = 0; i < 8; ++i) {
    digitalWrite(clk_, LOW);
    digitalWrite(dio_, (data & 0x01) ? HIGH : LOW);
    delayMicroseconds(5);
    digitalWrite(clk_, HIGH);
    delayMicroseconds(5);
    data >>= 1;
  }
  // ACK slot
  digitalWrite(clk_, LOW);
  pinMode(dio_, INPUT_PULLUP);
  delayMicroseconds(5);
  digitalWrite(clk_, HIGH);
  bool ack = (digitalRead(dio_) == LOW);
  delayMicroseconds(5);
  digitalWrite(clk_, LOW);
  pinMode(dio_, OUTPUT);
  return ack;
}

uint8_t Tm1637::encodeDigit(uint8_t d) {
  return d < 10 ? kDigitToSeg[d] : 0x00;
}

void Tm1637::showRaw(const uint8_t digits[4]) {
  start();
  writeByte(0x40);            // data command: auto-increment, write display
  stop();
  start();
  writeByte(0xC0);            // address of digit 0
  for (uint8_t i = 0; i < 4; ++i) writeByte(digits[i]);
  stop();
  setBrightness(brightness_);
}

void Tm1637::showNumber4(uint16_t value) {
  if (value > 9999) value = 9999;
  uint8_t digits[4];
  digits[3] = encodeDigit((uint8_t)(value % 10));
  digits[2] = encodeDigit((uint8_t)((value / 10) % 10));
  digits[1] = encodeDigit((uint8_t)((value / 100) % 10));
  digits[0] = encodeDigit((uint8_t)((value / 1000) % 10));
  showRaw(digits);
}

void Tm1637::clear() {
  uint8_t blank[4] = {0, 0, 0, 0};
  showRaw(blank);
}

void Tm1637::setBrightness(uint8_t level) {
  brightness_ = level > 7 ? 7 : level;
  start();
  writeByte((uint8_t)(0x88 | brightness_));   // display control: on, pulse width
  stop();
}
