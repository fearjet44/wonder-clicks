#pragma once

// Pure musical-scale, octave, and keyboard-mapping helpers for Dinosaur World.
// Kept free of raylib so headless unit tests can verify every interval and key.

constexpr int kDinoScaleNotes = 8;
constexpr int kDinoOctaveMin = -2;  // Mega Bass (C1-C2)
constexpr int kDinoOctaveMax = 2;   // Baby Chirp (C5-C6)
constexpr int kDinoOctaveCount = kDinoOctaveMax - kDinoOctaveMin + 1;
constexpr int kDinoBaseRootMidi = 48;  // C3: deep, chesty classic dinosaur register

enum class DinoScaleMode { Major = 0, Pentatonic = 1, Blues = 2, Count = 3 };

struct DinoKeyHit {
  int dinoIndex = -1;             // 0..7, or -1 if reserved for a scene control
  bool isDirectScaleKey = false;  // true for A-K and 1-8
};

int clampDinoOctave(int octaveOffset);
int dinoOctaveBankIndex(int octaveOffset);  // maps [-2..+2] -> [0..4]
const char* dinoOctaveName(int octaveOffset);
const char* dinoScaleModeName(DinoScaleMode mode);
const char* dinoKeyLabel(int index);      // "A", "S", "D", "F", "G", "H", "J", "K"
const char* dinoNumLabel(int index);      // "1".."8"
const char* dinoNoteLabel(DinoScaleMode mode, int index);
const char* dinoSolfegeLabel(DinoScaleMode mode, int index);
int dinoScaleSemitone(DinoScaleMode mode, int index);  // semitones above scale root
int dinoMidiNote(DinoScaleMode mode, int index, int octaveOffset);
// Pitch multiplier relative to the pre-rendered C major voice for that octave.
float dinoScalePitchMult(DinoScaleMode mode, int index);
// Maps any typed character to one of the 8 dinosaurs (returns -1 for scene controls).
DinoKeyHit mapCharToDino(int codepoint);
