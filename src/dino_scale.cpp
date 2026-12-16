#include "dino_scale.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

int wrapIndex(int index) {
  int r = index % kDinoScaleNotes;
  return r < 0 ? r + kDinoScaleNotes : r;
}

int modeIndex(DinoScaleMode mode) {
  int m = static_cast<int>(mode);
  int c = static_cast<int>(DinoScaleMode::Count);
  m %= c;
  return m < 0 ? m + c : m;
}

constexpr int kSemitones[static_cast<int>(DinoScaleMode::Count)][kDinoScaleNotes] = {
    // Major: Do Re Mi Fa Sol La Ti Do
    {0, 2, 4, 5, 7, 9, 11, 12},
    // Pentatonic: Do Re Mi Sol La Do Re Mi
    {0, 2, 4, 7, 9, 12, 14, 16},
    // Dino Blues: C Eb F Gb G Bb C Eb
    {0, 3, 5, 6, 7, 10, 12, 15},
};

}  // namespace

int clampDinoOctave(int octaveOffset) {
  return std::clamp(octaveOffset, kDinoOctaveMin, kDinoOctaveMax);
}

int dinoOctaveBankIndex(int octaveOffset) {
  return clampDinoOctave(octaveOffset) - kDinoOctaveMin;
}

const char* dinoOctaveName(int octaveOffset) {
  static const char* kNames[kDinoOctaveCount] = {
      "Mega -2",     // C1-C2
      "Giant -1",    // C2-C3
      "Roar 0",      // C3-C4 (default)
      "Bright +1",   // C4-C5
      "Baby +2",     // C5-C6
  };
  return kNames[dinoOctaveBankIndex(octaveOffset)];
}

const char* dinoScaleModeName(DinoScaleMode mode) {
  static const char* kNames[] = {"Major Scale", "Pentatonic", "Dino Blues"};
  return kNames[modeIndex(mode)];
}

const char* dinoKeyLabel(int index) {
  static const char* kKeys[kDinoScaleNotes] = {"A", "S", "D", "F", "G", "H", "J", "K"};
  return kKeys[wrapIndex(index)];
}

const char* dinoNumLabel(int index) {
  static const char* kNums[kDinoScaleNotes] = {"1", "2", "3", "4", "5", "6", "7", "8"};
  return kNums[wrapIndex(index)];
}

const char* dinoNoteLabel(DinoScaleMode mode, int index) {
  static const char* kLabels[static_cast<int>(DinoScaleMode::Count)][kDinoScaleNotes] = {
      {"C", "D", "E", "F", "G", "A", "B", "C"},
      {"C", "D", "E", "G", "A", "C", "D", "E"},
      {"C", "Eb", "F", "Gb", "G", "Bb", "C", "Eb"},
  };
  return kLabels[modeIndex(mode)][wrapIndex(index)];
}

const char* dinoSolfegeLabel(DinoScaleMode mode, int index) {
  static const char* kLabels[static_cast<int>(DinoScaleMode::Count)][kDinoScaleNotes] = {
      {"DO", "RE", "MI", "FA", "SOL", "LA", "TI", "DO"},
      {"DO", "RE", "MI", "SOL", "LA", "DO", "RE", "MI"},
      {"DO", "ME", "FA", "FI", "SOL", "TE", "DO", "ME"},
  };
  return kLabels[modeIndex(mode)][wrapIndex(index)];
}

int dinoScaleSemitone(DinoScaleMode mode, int index) {
  return kSemitones[modeIndex(mode)][wrapIndex(index)];
}

int dinoMidiNote(DinoScaleMode mode, int index, int octaveOffset) {
  int oct = clampDinoOctave(octaveOffset);
  return kDinoBaseRootMidi + oct * 12 + dinoScaleSemitone(mode, index);
}

float dinoScalePitchMult(DinoScaleMode mode, int index) {
  int idx = wrapIndex(index);
  int target = kSemitones[modeIndex(mode)][idx];
  int base = kSemitones[0][idx];
  if (target == base) return 1.0f;
  return std::pow(2.0f, static_cast<float>(target - base) / 12.0f);
}

DinoKeyHit mapCharToDino(int cp) {
  if (cp == ' ' || cp == '9' || cp == '0' || cp == '-' || cp == '_' || cp == '=' || cp == '+' || cp == '[' ||
      cp == ']') {
    return {-1, false};
  }

  // Number row 1..8 maps directly to scale notes 0..7.
  if (cp >= '1' && cp <= '8') return {cp - '1', true};

  int upper = (cp >= 'a' && cp <= 'z') ? (cp - 'a' + 'A') : cp;

  // Home row A S D F G H J K maps directly to the 8 scale dinosaurs.
  switch (upper) {
    case 'A': return {0, true};
    case 'S': return {1, true};
    case 'D': return {2, true};
    case 'F': return {3, true};
    case 'G': return {4, true};
    case 'H': return {5, true};
    case 'J': return {6, true};
    case 'K': return {7, true};

    // Top row Q..P maps left-to-right across the 8 dinosaurs.
    case 'Q': return {0, false};
    case 'W': return {1, false};
    case 'E': return {2, false};
    case 'R': return {3, false};
    case 'T': return {4, false};
    case 'Y': return {5, false};
    case 'U': return {6, false};
    case 'I': return {7, false};
    case 'O': return {6, false};
    case 'P': return {7, false};

    // Extra right-side home row keys stay high on the right.
    case 'L': return {7, false};
    case ';':
    case ':': return {7, false};

    // Bottom row Z..M maps left-to-right across the dinosaurs.
    case 'Z': return {0, false};
    case 'X': return {1, false};
    case 'C': return {2, false};
    case 'V': return {3, false};
    case 'B': return {4, false};
    case 'N': return {5, false};
    case 'M': return {6, false};
    case ',':
    case '<': return {7, false};
    case '.':
    case '>': return {7, false};
    case '/':
    case '?': return {7, false};
    default: break;
  }

  // Any remaining printable key still plays a musical dinosaur.
  if (cp > 32) return {std::abs(cp) % kDinoScaleNotes, false};
  return {-1, false};
}
