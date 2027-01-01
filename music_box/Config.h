// Pin map and tuning constants for the Arduino music box (target: Arduino Uno / Nano, ATmega328P).
#pragma once
#include <stdint.h>

// ---- Pin map (Arduino Uno R3 / Nano) -----------------------------------
constexpr uint8_t PIN_TM_CLK   = 2;   // TM1637 4-digit display, clock
constexpr uint8_t PIN_TM_DIO   = 3;   // TM1637 4-digit display, data
constexpr uint8_t PIN_BTN_PREV = 4;   // button to GND (internal pull-up)
constexpr uint8_t PIN_BTN_PLAY = 5;   // button to GND (internal pull-up)
constexpr uint8_t PIN_BTN_NEXT = 6;   // button to GND (internal pull-up)
constexpr uint8_t PIN_BUZZER   = 8;   // PASSIVE buzzer / piezo, other leg to GND
constexpr uint8_t PIN_SERVO    = 9;   // lid / crank servo signal (SG90)
constexpr uint8_t PIN_LED      = 13;  // on-board LED, blinks on the beat
// LCD 1602 with PCF8574 I2C backpack uses A4 (SDA) / A5 (SCL) via Wire.

// ---- Display -----------------------------------------------------------
constexpr uint8_t LCD_ADDR = 0x27;    // PCF8574 default; try 0x3F if nothing shows
constexpr uint8_t LCD_COLS = 16;
constexpr uint8_t LCD_ROWS = 2;

// ---- Servo "lid" animation ---------------------------------------------
constexpr uint8_t SERVO_LID_CLOSED = 12;   // degrees when paused / stopped
constexpr uint8_t SERVO_LID_BASE   = 74;   // degrees when playing (lid open)
constexpr uint8_t SERVO_LID_SWING  = 10;   // +/- degrees, one swing per beat
constexpr uint16_t SERVO_PERIOD_MS = 20;   // servo update period

// ---- Buttons -----------------------------------------------------------
constexpr uint16_t DEBOUNCE_MS   = 25;
constexpr uint16_t LONG_PRESS_MS = 700;

// ---- Player limits -----------------------------------------------------
constexpr uint8_t  BPM_MIN = 40;
constexpr uint8_t  BPM_MAX = 240;
constexpr uint8_t  TICKS_PER_BEAT = 4;     // 16th-note grid, 4 ticks per quarter note
constexpr uint8_t  TICKS_PER_BAR  = 16;    // 4/4 time

// ---- EEPROM layout -----------------------------------------------------
constexpr uint8_t EEPROM_ADDR_SONG  = 0;
constexpr uint8_t EEPROM_ADDR_MAGIC = 1;
constexpr uint8_t EEPROM_MAGIC      = 0x5A;
