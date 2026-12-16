#pragma once

// Pure musical-scale and keyboard-mapping helpers for Dinosaur World.
// Kept free of raylib so headless unit tests can verify every interval and key.

constexpr int kDinoScaleNotes = 8;

enum class DinoScaleMode { Major = 0, Pentatonic = 1, Blues = 2, Count = 3 };

struct DinoKeyHit {
  int dinoIndex = -1;          // 0..7, or -1 if reserved for a scene control
  bool isDirectScaleKey = false;  // true for A-K and 1-8
};

const char* dinoScaleModeName(DinoScaleMode mode);
const char* dinoKeyLabel(int index);      // "A", "S", "D", "F", "G", "H", "J", "K"
const char* dinoNumLabel(int index);      // "1".."8"
const char* dinoNoteLabel(DinoScaleMode mode, int index);
const char* dinoSolfegeLabel(DinoScaleMode mode, int index);
int dinoScaleSemitone(DinoScaleMode mode, int index);  // semitones above C4
// Pitch multiplier relative to the pre-rendered C major dinosaur roar voices.
float dinoScalePitchMult(DinoScaleMode mode, int index);
// Maps any typed character to one of the 8 dinosaurs (returns -1 for space, '9', '0').
DinoKeyHit mapCharToDino(int codepoint);
