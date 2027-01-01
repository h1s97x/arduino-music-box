// Shared data types for the song format (kept separate so Player.h can see them
// without pulling the whole PROGMEM song tables into every translation unit).
#pragma once
#include <stdint.h>
#include <avr/pgmspace.h>

// One note on the 16th-note grid (tick = one 16th note).
struct NoteEvent { uint16_t start; uint16_t dur; uint8_t midi; };
struct Track { const NoteEvent* events; uint16_t count; };
struct Song { const char* title; uint8_t bpm; uint16_t lengthTicks; Track melody; Track bass; };
