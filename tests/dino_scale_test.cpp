#include "dino_scale.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void expect(bool cond, const std::string& msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << '\n';
    ++g_failures;
  }
}

void expectNear(float actual, float expected, float eps, const std::string& msg) {
  if (std::fabs(actual - expected) > eps) {
    std::cerr << "FAIL: " << msg << " (got " << actual << ", expected " << expected << ")\n";
    ++g_failures;
  }
}

void testMajorScaleIntervals() {
  const int expected[kDinoScaleNotes] = {0, 2, 4, 5, 7, 9, 11, 12};
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    expect(dinoScaleSemitone(DinoScaleMode::Major, i) == expected[i],
           "Major scale semitone mismatch at " + std::to_string(i));
    expectNear(dinoScalePitchMult(DinoScaleMode::Major, i), 1.0f, 1e-5f,
               "Major scale pitch mult should be 1.0 at " + std::to_string(i));
  }
}

void testAlternateScalesAscending() {
  for (DinoScaleMode mode : {DinoScaleMode::Major, DinoScaleMode::Pentatonic, DinoScaleMode::Blues}) {
    int prev = -1;
    for (int i = 0; i < kDinoScaleNotes; ++i) {
      int st = dinoScaleSemitone(mode, i);
      expect(st > prev, "Scale must strictly ascend for mode " + std::string(dinoScaleModeName(mode)));
      prev = st;
      float mult = dinoScalePitchMult(mode, i);
      expect(mult > 0.5f && mult < 2.0f, "Pitch multiplier out of clean vocal shift range");
    }
  }
  // Pentatonic degree 3 (G4, +7) vs Major degree 3 (F4, +5) is +2 semitones.
  expectNear(dinoScalePitchMult(DinoScaleMode::Pentatonic, 3), std::pow(2.0f, 2.0f / 12.0f), 1e-4f,
             "Pentatonic index 3 should shift +2 semitones");
  // Blues degree 1 (Eb4, +3) vs Major degree 1 (D4, +2) is +1 semitone.
  expectNear(dinoScalePitchMult(DinoScaleMode::Blues, 1), std::pow(2.0f, 1.0f / 12.0f), 1e-4f,
             "Blues index 1 should shift +1 semitone");
}

void testDirectScaleKeys() {
  const char lower[] = "asdfghjk";
  const char upper[] = "ASDFGHJK";
  const char nums[] = "12345678";
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    DinoKeyHit hLow = mapCharToDino(lower[i]);
    expect(hLow.dinoIndex == i && hLow.isDirectScaleKey,
           "Lowercase home row key should map directly to dino " + std::to_string(i));
    DinoKeyHit hUp = mapCharToDino(upper[i]);
    expect(hUp.dinoIndex == i && hUp.isDirectScaleKey,
           "Uppercase home row key should map directly to dino " + std::to_string(i));
    DinoKeyHit hNum = mapCharToDino(nums[i]);
    expect(hNum.dinoIndex == i && hNum.isDirectScaleKey,
           "Number key should map directly to dino " + std::to_string(i));
  }
}

void testSpatialKeyboardRowsAndControls() {
  const char topRow[] = "qwertyui";
  const char botRow[] = "zxcvbnm,";
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    DinoKeyHit t = mapCharToDino(topRow[i]);
    expect(t.dinoIndex == i && !t.isDirectScaleKey, "Top row should map left-to-right at " + std::to_string(i));
    DinoKeyHit b = mapCharToDino(botRow[i]);
    expect(b.dinoIndex == i && !b.isDirectScaleKey, "Bottom row should map left-to-right at " + std::to_string(i));
  }
  expect(mapCharToDino(' ').dinoIndex == -1, "Space should be reserved for chorus roar");
  expect(mapCharToDino('9').dinoIndex == -1, "9 should be reserved for scale switch");
  expect(mapCharToDino('0').dinoIndex == -1, "0 should be reserved for demo tune");
  expect(mapCharToDino('-').dinoIndex == -1, "- should be reserved for octave down");
  expect(mapCharToDino('=').dinoIndex == -1, "= should be reserved for octave up");
  expect(mapCharToDino('+').dinoIndex == -1, "+ should be reserved for octave up");
  expect(mapCharToDino('[').dinoIndex == -1, "[ should be reserved for octave down");
  expect(mapCharToDino(']').dinoIndex == -1, "] should be reserved for octave up");
}

void testOctaveShifting() {
  expect(clampDinoOctave(-5) == kDinoOctaveMin, "Octave should clamp at min");
  expect(clampDinoOctave(5) == kDinoOctaveMax, "Octave should clamp at max");
  expect(dinoOctaveBankIndex(kDinoOctaveMin) == 0, "Min octave bank index should be 0");
  expect(dinoOctaveBankIndex(kDinoOctaveMax) == kDinoOctaveCount - 1, "Max octave bank index should be count - 1");
  expect(dinoMidiNote(DinoScaleMode::Major, 0, 0) == 48, "Default C dino should start at deep C3 (MIDI 48)");
  expect(dinoMidiNote(DinoScaleMode::Major, 0, -2) == 24, "Mega -2 C dino should drop to C1 (MIDI 24)");
  expect(dinoMidiNote(DinoScaleMode::Major, 7, 2) == 84, "Baby +2 high C dino should reach C6 (MIDI 84)");
  expect(std::string(dinoOctaveName(-2)) == "Mega -2", "Octave -2 label mismatch");
  expect(std::string(dinoOctaveName(0)) == "Roar 0", "Octave 0 label mismatch");
  expect(std::string(dinoOctaveName(2)) == "Baby +2", "Octave +2 label mismatch");
}

void testLabelsAndWrapping() {
  expect(std::string(dinoNoteLabel(DinoScaleMode::Major, 0)) == "C", "Major 0 note should be C");
  expect(std::string(dinoSolfegeLabel(DinoScaleMode::Major, 4)) == "SOL", "Major 4 solfege should be SOL");
  expect(std::string(dinoKeyLabel(7)) == "K", "Index 7 key label should be K");
  expect(std::string(dinoNumLabel(7)) == "8", "Index 7 num label should be 8");
  // Out-of-bounds indices must safely wrap without crashing.
  expect(dinoScaleSemitone(DinoScaleMode::Major, -1) == 12, "Negative index should wrap cleanly");
  expect(dinoScaleSemitone(DinoScaleMode::Major, 8) == 0, "Index 8 should wrap cleanly");
}

}  // namespace

int main() {
  testMajorScaleIntervals();
  testAlternateScalesAscending();
  testDirectScaleKeys();
  testSpatialKeyboardRowsAndControls();
  testOctaveShifting();
  testLabelsAndWrapping();
  if (g_failures > 0) {
    std::cerr << g_failures << " dino scale test failure(s)\n";
    return 1;
  }
  std::cout << "All dino scale tests passed.\n";
  return 0;
}
