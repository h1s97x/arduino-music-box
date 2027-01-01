// Non-blocking two-voice "music box comb" sequencer.
//
// Every song is a 16th-note grid with two tracks (melody + bass arpeggio), stored in flash.
// When melody and bass attack together on the same tick, the tick is split 75% / 25%
// (melody first, then bass) which gives the characteristic music-box "plink" shimmer.
// Sustained notes get a short silence gap at the end of every tick to mimic a plucked comb tooth.
#pragma once
#include <Arduino.h>
#include "Config.h"
#include "Notes.h"
#include "SongTypes.h"

class Player {
public:
  void begin();
  void loadSong(uint8_t index, bool autoPlay = true);
  void nextSong();
  void prevSong();
  void togglePlay();
  void restart();
  void stop();
  void adjustBpm(int8_t delta);
  void update();

  bool isPlaying() const { return playing; }
  bool isLoaded() const { return loaded; }
  uint8_t songIndex() const { return songIndex_; }
  uint8_t songCount() const;
  const char* title() const { return title_; }   // PROGMEM string
  uint8_t bpm() const { return bpm_; }
  uint8_t progressPercent() const;
  uint16_t elapsedSeconds() const;
  uint16_t totalSeconds() const;
  uint16_t beatPhaseMs() const;   // milliseconds since the current beat started
  uint16_t beatMs() const;        // duration of one beat

private:
  struct TrackCursor {
    uint16_t next;
    uint16_t activeEnd;
    uint16_t activeFreq;
    bool active;
  };

  void fetchSong(uint8_t index);
  void rewind();
  void advanceTrack(TrackCursor& cur, const NoteEvent* events, uint16_t count,
                    uint16_t tick, bool& newNote);
  void buildSegments(uint16_t tick);
  void rebuildSegmentsNoAdvance();
  void computeSegments(bool melNew, bool basNew);
  void applySegments(uint16_t elapsedMs, bool restartTone);
  uint16_t tickMs() const;
  uint16_t elapsedInTick() const;

  uint8_t songIndex_ = 0;
  uint8_t bpm_ = 120;
  uint16_t lengthTicks_ = 0;
  const char* title_ = nullptr;
  const NoteEvent* melody_ = nullptr;
  const NoteEvent* bass_ = nullptr;
  uint16_t melodyCount_ = 0;
  uint16_t bassCount_ = 0;

  uint16_t currentTick_ = 0;
  uint32_t tickStartMs_ = 0;
  uint16_t pauseOffsetMs_ = 0;
  bool playing = false;
  bool loaded = false;

  TrackCursor melCur_ = {0, 0, 0, false};
  TrackCursor basCur_ = {0, 0, 0, false};

  uint8_t segCount_ = 0;
  uint8_t segIndex_ = 0xFF;
  uint16_t segFreq_[2] = {0, 0};
  uint16_t segDur_[2] = {0, 0};
};
