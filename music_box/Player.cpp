#include <avr/pgmspace.h>
#include "Player.h"
#include "Songs.h"

uint8_t Player::songCount() const {
  return (uint8_t)SONG_COUNT;
}

void Player::begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);
  loaded = false;
  playing = false;
}

uint16_t Player::tickMs() const {
  return (uint16_t)(60000UL / ((uint32_t)bpm_ * TICKS_PER_BEAT));
}

void Player::fetchSong(uint8_t index) {
  songIndex_ = (uint8_t)(index % songCount());
  const Song* s = &SONGS[songIndex_];
  title_ = (const char*)pgm_read_word(&s->title);
  bpm_ = pgm_read_byte(&s->bpm);
  lengthTicks_ = pgm_read_word(&s->lengthTicks);
  melody_ = (const NoteEvent*)pgm_read_word(&s->melody.events);
  melodyCount_ = pgm_read_word(&s->melody.count);
  bass_ = (const NoteEvent*)pgm_read_word(&s->bass.events);
  bassCount_ = pgm_read_word(&s->bass.count);
}

void Player::rewind() {
  currentTick_ = 0;
  melCur_.next = 0; melCur_.active = false; melCur_.activeEnd = 0; melCur_.activeFreq = 0;
  basCur_.next = 0; basCur_.active = false; basCur_.activeEnd = 0; basCur_.activeFreq = 0;
  pauseOffsetMs_ = 0;
  tickStartMs_ = millis();
  segCount_ = 0;
  segIndex_ = 0xFF;
  noTone(PIN_BUZZER);
}

void Player::loadSong(uint8_t index, bool autoPlay) {
  loaded = true;
  fetchSong(index);
  rewind();
  playing = autoPlay;
  if (playing) {
    tickStartMs_ = millis();
    buildSegments(0);
    applySegments(0, true);
  }
}

void Player::advanceTrack(TrackCursor& cur, const NoteEvent* events, uint16_t count,
                          uint16_t tick, bool& newNote) {
  newNote = false;
  while (cur.next < count) {
    const NoteEvent* e = &events[cur.next];
    uint16_t start = pgm_read_word(&e->start);
    if (start > tick) break;
    uint16_t dur = pgm_read_word(&e->dur);
    uint8_t midi = pgm_read_byte(&e->midi);
    cur.next++;
    if (tick < (uint16_t)(start + dur)) {
      cur.active = true;
      cur.activeEnd = (uint16_t)(start + dur);
      cur.activeFreq = noteFreq(midi);
      if (start == tick) newNote = true;
    }
  }
  if (cur.active && tick >= cur.activeEnd) cur.active = false;
}

void Player::buildSegments(uint16_t tick) {
  bool melNew = false, basNew = false;
  advanceTrack(melCur_, melody_, melodyCount_, tick, melNew);
  advanceTrack(basCur_, bass_, bassCount_, tick, basNew);
  computeSegments(melNew, basNew);
}

void Player::rebuildSegmentsNoAdvance() {
  computeSegments(false, false);
}

void Player::computeSegments(bool melNew, bool basNew) {
  bool mel = melCur_.active && melCur_.activeFreq != 0;
  bool bas = basCur_.active && basCur_.activeFreq != 0;
  uint16_t t = tickMs();
  uint16_t pluck = (uint16_t)((uint32_t)t * 7 / 8);
  if (pluck < 8) pluck = t;

  segCount_ = 0;
  if (mel && bas && melCur_.activeFreq != basCur_.activeFreq && (melNew || basNew)) {
    // Two voices attack on the same tick: melody first, bass chimes in at the tail.
    uint16_t d1 = (uint16_t)((uint32_t)t * 3 / 4);
    uint16_t d2 = (uint16_t)(t - d1);
    if (d2 >= 8) {
      segFreq_[0] = melCur_.activeFreq; segDur_[0] = d1;
      segFreq_[1] = basCur_.activeFreq; segDur_[1] = d2;
      segCount_ = 2;
      return;
    }
  }
  if (mel) {
    segFreq_[0] = melCur_.activeFreq;
    segDur_[0] = pluck;
    segCount_ = 1;
  } else if (bas) {
    segFreq_[0] = basCur_.activeFreq;
    segDur_[0] = pluck;
    segCount_ = 1;
  }
}

void Player::applySegments(uint16_t elapsedMs, bool restartTone) {
  if (restartTone) segIndex_ = 0xFF;
  uint16_t acc = 0;
  for (uint8_t i = 0; i < segCount_; ++i) {
    uint16_t end = (uint16_t)(acc + segDur_[i]);
    if (elapsedMs < end) {
      if (segIndex_ != i) {
        segIndex_ = i;
        tone(PIN_BUZZER, segFreq_[i]);
      }
      return;
    }
    acc = end;
  }
  if (segIndex_ != segCount_) {
    segIndex_ = segCount_;
    noTone(PIN_BUZZER);
  }
}

void Player::update() {
  if (!loaded || !playing) return;
  uint32_t now = millis();
  uint16_t t = tickMs();
  uint32_t elapsed = now - tickStartMs_;
  if (elapsed >= t) {
    uint16_t missed = (uint16_t)(elapsed / t);
    currentTick_ = (uint16_t)(currentTick_ + missed);
    tickStartMs_ += (uint32_t)missed * t;
    if (currentTick_ >= lengthTicks_) {
      currentTick_ = (uint16_t)(currentTick_ % lengthTicks_);
      // Loop: restart the cursors and seek silently to the new position.
      melCur_.next = 0; melCur_.active = false; melCur_.activeEnd = 0;
      basCur_.next = 0; basCur_.active = false; basCur_.activeEnd = 0;
    }
    buildSegments(currentTick_);
    applySegments((uint16_t)(now - tickStartMs_), true);
  } else {
    applySegments((uint16_t)elapsed, false);
  }
}

uint16_t Player::elapsedInTick() const {
  if (!loaded) return 0;
  if (!playing) return pauseOffsetMs_;
  uint16_t t = tickMs();
  uint32_t e = millis() - tickStartMs_;
  if (e >= t) e = (uint32_t)t - 1;
  return (uint16_t)e;
}

void Player::togglePlay() {
  if (!loaded) return;
  if (playing) {
    pauseOffsetMs_ = elapsedInTick();
    playing = false;
    noTone(PIN_BUZZER);
    segIndex_ = 0xFF;
  } else {
    playing = true;
    tickStartMs_ = millis() - pauseOffsetMs_;
    applySegments(pauseOffsetMs_, true);
  }
}

void Player::restart() {
  if (!loaded) return;
  bool wasPlaying = playing;
  rewind();
  playing = wasPlaying;
  if (playing) {
    tickStartMs_ = millis();
    buildSegments(0);
    applySegments(0, true);
  }
}

void Player::stop() {
  playing = false;
  rewind();
}

void Player::nextSong() {
  loadSong((uint8_t)((songIndex_ + 1) % songCount()), true);
}

void Player::prevSong() {
  loadSong((uint8_t)((songIndex_ + songCount() - 1) % songCount()), true);
}

void Player::adjustBpm(int8_t delta) {
  int16_t v = (int16_t)bpm_ + delta;
  if (v < BPM_MIN) v = BPM_MIN;
  if (v > BPM_MAX) v = BPM_MAX;
  bpm_ = (uint8_t)v;
  if (!loaded) return;
  rebuildSegmentsNoAdvance();
  if (playing) {
    tickStartMs_ = millis();
    pauseOffsetMs_ = 0;
    applySegments(0, true);
  } else {
    uint16_t t = tickMs();
    if (pauseOffsetMs_ >= t) pauseOffsetMs_ = (uint16_t)(t - 1);
    segIndex_ = 0xFF;
  }
}

uint8_t Player::progressPercent() const {
  if (lengthTicks_ == 0) return 0;
  uint16_t p = (uint16_t)(((uint32_t)currentTick_ * 100UL) / lengthTicks_);
  return (uint8_t)(p > 100 ? 100 : p);
}

uint16_t Player::elapsedSeconds() const {
  uint32_t ms = (uint32_t)currentTick_ * tickMs() + elapsedInTick();
  return (uint16_t)(ms / 1000UL);
}

uint16_t Player::totalSeconds() const {
  return (uint16_t)(((uint32_t)lengthTicks_ * tickMs()) / 1000UL);
}

uint16_t Player::beatPhaseMs() const {
  uint16_t t = tickMs();
  return (uint16_t)((currentTick_ % TICKS_PER_BEAT) * t + elapsedInTick());
}

uint16_t Player::beatMs() const {
  return (uint16_t)(tickMs() * TICKS_PER_BEAT);
}
