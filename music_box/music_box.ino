/*
 * Arduino 八音盒 (Music Box) — Uno / Nano (ATmega328P)
 *
 * 玩法：被动蜂鸣器演奏“双声部梳齿八音盒”旋律（主旋律 + 低音琶音，全部存 Flash），
 *       1602 I2C 液晶显示曲名与进度条，TM1637 四位数码管显示“曲目号 + 进度百分比”，
 *       舵机在播放时打开“盒盖”并每拍摆动一次，板载 LED 随节拍闪烁，三颗按键切换曲目 / 暂停 / 调速。
 *
 * 按键：
 *   PREV 单击：上一曲        PREV 长按：速度 -5 BPM
 *   PLAY 单击：播放 / 暂停   PLAY 长按：重头播放
 *   NEXT 单击：下一曲        NEXT 长按：速度 +5 BPM
 *
 * 串口（9600）：1-4 选曲，空格 播放/暂停，n/p 下/上一曲，+/- 调速，r 重播，? 帮助。
 */
#include <Arduino.h>
#include <EEPROM.h>
#include <avr/pgmspace.h>
#include "Config.h"
#include "Player.h"
#include "Buttons.h"
#include "LcdI2C.h"
#include "Tm1637.h"
#include "Lid.h"

Player player;
Button btnPrev(PIN_BTN_PREV);
Button btnPlay(PIN_BTN_PLAY);
Button btnNext(PIN_BTN_NEXT);
LcdI2C lcd(LCD_ADDR);
Tm1637 tm(PIN_TM_CLK, PIN_TM_DIO);
Lid lid;

char lcdRow0[LCD_COLS + 1];
char lcdRow1[LCD_COLS + 1];
char shownRow0[LCD_COLS + 1] = "";
char shownRow1[LCD_COLS + 1] = "";
uint32_t lastDisplayMs = 0;
uint32_t bpmFlashUntilMs = 0;
uint16_t lastTmValue = 0xFFFF;
uint8_t lastTmBrightness = 0xFF;

// ---------------------------------------------------------------------------
static void copyProgmem(char* dst, const char* src, uint8_t maxLen) {
  uint8_t i = 0;
  for (; i < maxLen; ++i) {
    char c = (char)pgm_read_byte(src + i);
    if (c == 0) break;
    dst[i] = c;
  }
  dst[i] = 0;
}

static void logSong() {
  char title[16];
  copyProgmem(title, player.title(), 15);
  Serial.print(F("[SONG "));
  Serial.print(player.songIndex() + 1);
  Serial.print(F("/"));
  Serial.print(player.songCount());
  Serial.print(F("] "));
  Serial.print(title);
  Serial.print(F("  bpm="));
  Serial.print(player.bpm());
  Serial.print(F("  len="));
  Serial.print(player.totalSeconds());
  Serial.println(F("s"));
}

static void saveSong(uint8_t index) {
  EEPROM.update(EEPROM_ADDR_SONG, index);
  EEPROM.update(EEPROM_ADDR_MAGIC, EEPROM_MAGIC);
}

static void buildRows(uint32_t now) {
  // Row 0: "NN Title"
  char title[14];
  copyProgmem(title, player.title(), 13);
  snprintf_P(lcdRow0, sizeof(lcdRow0), PSTR("%02u %s"), (unsigned)(player.songIndex() + 1), title);

  // Row 1: either a temporary BPM readout or the progress bar "[##########] 042"
  if ((int32_t)(bpmFlashUntilMs - now) > 0) {
    snprintf_P(lcdRow1, sizeof(lcdRow1), PSTR("BPM %u   %s"), (unsigned)player.bpm(),
               player.isPlaying() ? PSTR("PLAY") : PSTR("PAUSE"));
    return;
  }
  uint8_t pct = player.progressPercent();
  uint8_t filled = (uint8_t)((uint16_t)pct * 10 / 100);
  char bar[11];
  for (uint8_t i = 0; i < 10; ++i) {
    if (i < filled) bar[i] = '#';
    else if (i == filled && filled < 10) bar[i] = '>';
    else bar[i] = '-';
  }
  bar[10] = 0;
  snprintf_P(lcdRow1, sizeof(lcdRow1), PSTR("[%s] %03u"), bar, (unsigned)pct);
}

static void refreshDisplay(uint32_t now, bool force) {
  if (!force && (uint32_t)(now - lastDisplayMs) < 150) return;
  lastDisplayMs = now;

  buildRows(now);
  if (force || strcmp(lcdRow0, shownRow0) != 0) {
    strcpy(shownRow0, lcdRow0);
    lcd.setCursor(0, 0);
    lcd.print(lcdRow0);
  }
  if (force || strcmp(lcdRow1, shownRow1) != 0) {
    strcpy(shownRow1, lcdRow1);
    lcd.setCursor(0, 1);
    lcd.print(lcdRow1);
  }

  uint16_t tmValue = (uint16_t)((player.songIndex() + 1) * 100 + player.progressPercent());
  if (tmValue != lastTmValue) {
    lastTmValue = tmValue;
    tm.showNumber4(tmValue);
  }
  uint8_t bright = player.isPlaying() ? 3 : 1;
  if (bright != lastTmBrightness) {
    lastTmBrightness = bright;
    tm.setBrightness(bright);
  }
}

static void printHelp() {
  Serial.println(F("Commands: 1-4 pick song, space play/pause, n/p next/prev, +/- bpm, r restart, ? help"));
}

static void handleSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c >= '1' && c <= '9') {
      uint8_t idx = (uint8_t)(c - '1');
      if (idx < player.songCount()) {
        player.loadSong(idx, true);
        saveSong(idx);
        logSong();
      }
    } else if (c == ' ') {
      player.togglePlay();
      if (player.isPlaying()) logSong();
      else Serial.println(F("[PAUSE]"));
    } else if (c == 'n' || c == 'N') {
      player.nextSong(); saveSong(player.songIndex()); logSong();
    } else if (c == 'p' || c == 'P') {
      player.prevSong(); saveSong(player.songIndex()); logSong();
    } else if (c == '+' || c == '-') {
      player.adjustBpm(c == '+' ? 5 : -5);
      bpmFlashUntilMs = millis() + 1500;
      Serial.print(F("[BPM] ")); Serial.println(player.bpm());
    } else if (c == 'r' || c == 'R') {
      player.restart();
      Serial.println(F("[RESTART]"));
    } else if (c == '?') {
      printHelp();
    }
  }
}

// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  btnPrev.begin();
  btnPlay.begin();
  btnNext.begin();

  lcd.begin();
  tm.begin();
  lid.begin(PIN_SERVO);
  player.begin();

  uint8_t idx = 0;
  if (EEPROM.read(EEPROM_ADDR_MAGIC) == EEPROM_MAGIC) {
    uint8_t saved = EEPROM.read(EEPROM_ADDR_SONG);
    if (saved < player.songCount()) idx = saved;
  }
  player.loadSong(idx, true);
  refreshDisplay(millis(), true);
  logSong();
  printHelp();
}

void loop() {
  uint32_t now = millis();
  bool changed = false;

  btnPrev.update(now);
  btnPlay.update(now);
  btnNext.update(now);
  handleSerial();

  if (btnPlay.takeClick()) {
    player.togglePlay();
    changed = true;
    if (player.isPlaying()) logSong();
    else Serial.println(F("[PAUSE]"));
  }
  if (btnPlay.takeLongPress()) {
    player.restart();
    changed = true;
    Serial.println(F("[RESTART]"));
  }
  if (btnNext.takeClick()) {
    player.nextSong();
    saveSong(player.songIndex());
    changed = true;
    logSong();
  }
  if (btnPrev.takeClick()) {
    player.prevSong();
    saveSong(player.songIndex());
    changed = true;
    logSong();
  }
  if (btnNext.takeLongPress()) {
    player.adjustBpm(5);
    bpmFlashUntilMs = now + 1500;
    changed = true;
    Serial.print(F("[BPM] ")); Serial.println(player.bpm());
  }
  if (btnPrev.takeLongPress()) {
    player.adjustBpm(-5);
    bpmFlashUntilMs = now + 1500;
    changed = true;
    Serial.print(F("[BPM] ")); Serial.println(player.bpm());
  }

  player.update();

  // Beat LED: lit during the first 70 ms of every beat while playing.
  bool beatLed = player.isPlaying() && player.beatPhaseMs() < 70;
  digitalWrite(PIN_LED, beatLed ? HIGH : LOW);

  // Servo lid: opens and swings once per beat, closes when paused.
  lid.update(now, player.isPlaying(), player.beatPhaseMs(), player.beatMs());

  refreshDisplay(now, changed);
}
