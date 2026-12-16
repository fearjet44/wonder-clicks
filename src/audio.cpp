#include "audio.hpp"

#include "dino_scale.hpp"
#include "raylib.h"
#include "shapes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

namespace {

constexpr int SR = 44100;
constexpr int kAliases = 4;
constexpr int kNoteCount = 12;
constexpr float TWO_PI = 6.28318530718f;

using Buf = std::vector<float>;

// ---------------------------------------------------------------------------
// Tiny synth toolkit
// ---------------------------------------------------------------------------

float midiHz(int midi) { return 440.0f * std::pow(2.0f, (midi - 69) / 12.0f); }

struct Noise {
  std::mt19937 eng{1234};
  std::uniform_real_distribution<float> d{-1.0f, 1.0f};
  float operator()() { return d(eng); }
};

enum class WaveShape { Sine, Square, Saw, Tri, Bell };

float osc(WaveShape w, float phase) {
  float p = phase - std::floor(phase);
  switch (w) {
    case WaveShape::Sine:
      return std::sin(TWO_PI * p);
    case WaveShape::Square:
      return p < 0.5f ? 0.6f : -0.6f;
    case WaveShape::Saw:
      return (2.0f * p - 1.0f) * 0.7f;
    case WaveShape::Tri:
      return (p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p);
    case WaveShape::Bell:
      return std::sin(TWO_PI * p) * 0.7f + std::sin(TWO_PI * p * 2.0f) * 0.25f + std::sin(TWO_PI * p * 3.0f) * 0.1f;
  }
  return 0.0f;
}

// Attack / release envelope with sustain in between, all in seconds.
float env(float t, float dur, float attack, float release) {
  if (t < 0 || t > dur) return 0.0f;
  float a = attack > 0 ? clampf(t / attack, 0.0f, 1.0f) : 1.0f;
  float r = release > 0 ? clampf((dur - t) / release, 0.0f, 1.0f) : 1.0f;
  return std::min(a, r);
}

// Adds a tone to `out` (mono) starting at sample `start`.
void addTone(Buf& out, int start, float dur, float hz, WaveShape w, float amp, float attack, float release,
             float decayRate = 0.0f, float vibHz = 0.0f, float vibDepth = 0.0f, float lowpass = 0.0f,
             float detune = 0.0f) {
  int n = static_cast<int>(dur * SR);
  float phase = 0.0f, phase2 = 0.0f, y = 0.0f;
  float lpA = lowpass > 0 ? clampf(TWO_PI * lowpass / SR, 0.0f, 1.0f) : 1.0f;
  for (int i = 0; i < n; ++i) {
    int idx = start + i;
    if (idx < 0) continue;
    if (idx >= static_cast<int>(out.size())) break;
    float t = static_cast<float>(i) / SR;
    float f = hz * (1.0f + vibDepth * std::sin(TWO_PI * vibHz * t));
    phase += f / SR;
    float s = osc(w, phase);
    if (detune > 0) {
      phase2 += f * (1.0f + detune) / SR;
      s = (s + osc(w, phase2)) * 0.5f;
    }
    float e = env(t, dur, attack, release);
    if (decayRate > 0) e *= std::exp(-decayRate * t);
    y += lpA * (s - y);
    out[idx] += y * e * amp;
  }
}

// Filtered noise burst: `lpStart`→`lpEnd` is a cutoff sweep, `hp` strips rumble.
void addNoise(Buf& out, int start, float dur, float amp, float attack, float release, float lpStart,
              float lpEnd, float hp = 0.0f, float decayRate = 0.0f, float amHz = 0.0f) {
  static Noise noise;
  int n = static_cast<int>(dur * SR);
  float y = 0.0f, hpPrev = 0.0f, hpY = 0.0f;
  float hpA = hp > 0 ? 1.0f / (1.0f + TWO_PI * hp / SR) : 0.0f;
  for (int i = 0; i < n; ++i) {
    int idx = start + i;
    if (idx < 0) continue;
    if (idx >= static_cast<int>(out.size())) break;
    float t = static_cast<float>(i) / SR;
    float x = noise();
    float cutoff = lerpf(lpStart, lpEnd, t / dur);
    float a = clampf(TWO_PI * cutoff / SR, 0.0f, 1.0f);
    y += a * (x - y);
    float s = y;
    if (hp > 0) {
      hpY = hpA * (hpY + s - hpPrev);
      hpPrev = s;
      s = hpY;
    }
    float e = env(t, dur, attack, release);
    if (decayRate > 0) e *= std::exp(-decayRate * t);
    if (amHz > 0) e *= 0.5f + 0.5f * std::sin(TWO_PI * amHz * t);
    out[idx] += s * e * amp;
  }
}

void addKick(Buf& out, int start, float amp) {
  int n = static_cast<int>(0.28f * SR);
  float phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    int idx = start + i;
    if (idx >= static_cast<int>(out.size())) break;
    float t = static_cast<float>(i) / SR;
    float f = 50.0f + 130.0f * std::exp(-t * 28.0f);
    phase += f / SR;
    float e = std::exp(-t * 11.0f);
    float click = (t < 0.004f) ? (1.0f - t / 0.004f) * 0.5f : 0.0f;
    out[idx] += (std::sin(TWO_PI * phase) * e + click) * amp;
  }
}

void addSnare(Buf& out, int start, float amp) {
  addNoise(out, start, 0.22f, amp * 0.9f, 0.001f, 0.1f, 6000.0f, 2500.0f, 600.0f, 14.0f);
  addTone(out, start, 0.15f, 190.0f, WaveShape::Sine, amp * 0.6f, 0.001f, 0.05f, 22.0f);
}

void addClap(Buf& out, int start, float amp) {
  for (int k = 0; k < 3; ++k) addNoise(out, start + k * 480, 0.06f, amp * 0.5f, 0.001f, 0.03f, 4000.0f, 2500.0f, 900.0f, 25.0f);
  addNoise(out, start + 1440, 0.25f, amp * 0.6f, 0.001f, 0.15f, 4500.0f, 2000.0f, 800.0f, 12.0f);
}

void addHat(Buf& out, int start, float amp, bool open) {
  addNoise(out, start, open ? 0.25f : 0.07f, amp, 0.001f, open ? 0.15f : 0.03f, 12000.0f, 9000.0f, 5000.0f,
           open ? 9.0f : 40.0f);
}

std::vector<int16_t> toPcm16(const Buf& mono) {
  std::vector<int16_t> pcm(mono.size());
  for (size_t i = 0; i < mono.size(); ++i) {
    float s = std::tanh(mono[i] * 1.1f);
    pcm[i] = static_cast<int16_t>(clampf(s, -1.0f, 1.0f) * 32000.0f);
  }
  return pcm;
}

// ---------------------------------------------------------------------------
// Sound effects
// ---------------------------------------------------------------------------

Buf makeSfx(Sfx s) {
  Buf b;
  auto alloc = [&](float dur) { b.assign(static_cast<size_t>(dur * SR) + 1, 0.0f); };
  switch (s) {
    case Sfx::Horn:
      alloc(0.4f);
      addTone(b, 0, 0.38f, 370.0f, WaveShape::Square, 0.35f, 0.01f, 0.1f, 0, 0, 0, 1800.0f);
      addTone(b, 0, 0.38f, 466.0f, WaveShape::Square, 0.35f, 0.01f, 0.1f, 0, 0, 0, 1800.0f);
      break;
    case Sfx::LowHorn:
      alloc(0.6f);
      addTone(b, 0, 0.58f, 185.0f, WaveShape::Square, 0.4f, 0.02f, 0.15f, 0, 0, 0, 1200.0f);
      addTone(b, 0, 0.58f, 233.0f, WaveShape::Square, 0.35f, 0.02f, 0.15f, 0, 0, 0, 1200.0f);
      break;
    case Sfx::Siren:
      alloc(1.3f);
      for (int k = 0; k < 4; ++k)
        addTone(b, static_cast<int>(k * 0.3f * SR), 0.3f, (k % 2 == 0) ? 620.0f : 820.0f, WaveShape::Square, 0.6f,
                0.02f, 0.03f, 0, 0, 0, 2500.0f);
      break;
    case Sfx::Whistle:
      alloc(0.9f);
      addTone(b, 0, 0.85f, 622.0f, WaveShape::Sine, 0.3f, 0.08f, 0.2f, 0, 5.0f, 0.01f);
      addTone(b, 0, 0.85f, 784.0f, WaveShape::Sine, 0.3f, 0.08f, 0.2f, 0, 5.0f, 0.01f);
      addTone(b, 0, 0.85f, 932.0f, WaveShape::Sine, 0.25f, 0.08f, 0.2f, 0, 5.0f, 0.01f);
      addNoise(b, 0, 0.85f, 0.05f, 0.08f, 0.2f, 3000.0f, 3000.0f, 1500.0f);
      break;
    case Sfx::BoatHorn:
      alloc(1.0f);
      addTone(b, 0, 0.95f, 98.0f, WaveShape::Saw, 0.45f, 0.12f, 0.25f, 0, 0, 0, 500.0f, 0.004f);
      addTone(b, 0, 0.95f, 147.0f, WaveShape::Saw, 0.3f, 0.12f, 0.25f, 0, 0, 0, 600.0f, 0.004f);
      break;
    case Sfx::Whoosh:
      alloc(0.8f);
      addNoise(b, 0, 0.78f, 0.6f, 0.3f, 0.35f, 400.0f, 2500.0f, 150.0f);
      break;
    case Sfx::Chop:
      alloc(0.8f);
      addNoise(b, 0, 0.78f, 0.6f, 0.05f, 0.2f, 900.0f, 900.0f, 80.0f, 0, 13.0f);
      addTone(b, 0, 0.78f, 55.0f, WaveShape::Sine, 0.3f, 0.05f, 0.2f, 0, 13.0f, 0.3f);
      break;
    case Sfx::Rocket:
      alloc(1.2f);
      addNoise(b, 0, 1.15f, 0.7f, 0.15f, 0.5f, 300.0f, 3500.0f, 60.0f);
      addTone(b, 0, 1.15f, 40.0f, WaveShape::Sine, 0.4f, 0.1f, 0.5f);
      break;
    case Sfx::Putt:
      alloc(0.6f);
      for (int k = 0; k < 9; ++k) {
        addTone(b, static_cast<int>(k * 0.06f * SR), 0.05f, 85.0f, WaveShape::Sine, 0.5f, 0.002f, 0.03f, 30.0f);
        addNoise(b, static_cast<int>(k * 0.06f * SR), 0.03f, 0.2f, 0.001f, 0.02f, 800.0f, 400.0f);
      }
      break;
    case Sfx::Beep:
      alloc(0.15f);
      addTone(b, 0, 0.13f, 880.0f, WaveShape::Square, 0.6f, 0.005f, 0.03f, 0, 0, 0, 3000.0f);
      break;
    case Sfx::Pop:
      alloc(0.12f);
      for (int i = 0; i < static_cast<int>(0.1f * SR); ++i) {
        float t = static_cast<float>(i) / SR;
        float f = 650.0f * std::exp(-t * 18.0f) + 150.0f;
        b[i] += std::sin(TWO_PI * f * t) * std::exp(-t * 35.0f) * 0.6f;
      }
      break;
    case Sfx::Sparkle: {
      alloc(0.55f);
      const float notes[] = {1046.5f, 1318.5f, 1568.0f, 2093.0f, 2637.0f};
      for (int k = 0; k < 5; ++k)
        addTone(b, static_cast<int>(k * 0.07f * SR), 0.3f, notes[k], WaveShape::Bell, 0.25f, 0.003f, 0.1f, 9.0f);
      break;
    }
    case Sfx::Cheer: {
      alloc(1.4f);
      addNoise(b, 0, 1.35f, 0.5f, 0.2f, 0.6f, 1800.0f, 900.0f, 300.0f);
      std::mt19937 eng{77};
      std::uniform_real_distribution<float> hz(240.0f, 620.0f), st(0.0f, 0.4f);
      for (int k = 0; k < 14; ++k)
        addTone(b, static_cast<int>(st(eng) * SR), 0.9f, hz(eng), WaveShape::Tri, 0.045f, 0.15f, 0.4f, 0, 6.0f, 0.03f,
                1200.0f);
      break;
    }
    case Sfx::Jump:
      alloc(0.3f);
      for (int i = 0; i < static_cast<int>(0.27f * SR); ++i) {
        float t = static_cast<float>(i) / SR;
        // Linear chirp 320 Hz -> 1120 Hz: phase = f0*t + (f1-f0)*t^2 / (2T)
        float ph = 320.0f * t + 400.0f * t * t / 0.27f;
        b[i] += osc(WaveShape::Square, ph) * env(t, 0.27f, 0.01f, 0.08f) * 0.55f;
      }
      break;
    case Sfx::Spin: {
      alloc(0.6f);
      const float notes[] = {523.3f, 659.3f, 784.0f, 1046.5f, 784.0f, 659.3f, 523.3f, 659.3f};
      for (int k = 0; k < 8; ++k)
        addTone(b, static_cast<int>(k * 0.06f * SR), 0.14f, notes[k], WaveShape::Tri, 0.3f, 0.003f, 0.06f, 6.0f);
      break;
    }
    case Sfx::Click:
      alloc(0.06f);
      addNoise(b, 0, 0.05f, 0.5f, 0.001f, 0.03f, 5000.0f, 2000.0f, 1500.0f, 60.0f);
      break;
    case Sfx::Stomp: {
      alloc(0.42f);
      addKick(b, 0, 0.95f);
      addTone(b, 0, 0.32f, 58.0f, WaveShape::Sine, 0.55f, 0.005f, 0.18f, 7.0f);
      addNoise(b, 0, 0.24f, 0.4f, 0.002f, 0.14f, 900.0f, 220.0f, 45.0f, 12.0f);
      break;
    }
    case Sfx::Volcano: {
      alloc(1.05f);
      addKick(b, 0, 0.7f);
      addNoise(b, 0, 0.85f, 0.45f, 0.06f, 0.45f, 500.0f, 2200.0f, 90.0f, 2.5f);
      const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f, 1318.5f};
      for (int k = 0; k < 5; ++k)
        addTone(b, static_cast<int>((0.08f + k * 0.075f) * SR), 0.34f, notes[k], WaveShape::Bell, 0.22f, 0.005f, 0.15f,
                7.0f);
      break;
    }
    case Sfx::Count:
      break;
  }
  return b;
}

Buf makeDinoRoar(int index, int octaveOffset) {
  // Eight distinct prehistoric voices synthesized cleanly across 5 octaves
  // (octaveOffset -2..+2 around C3..C4) with dual-formant throat/snout cavities
  // and organic asymmetric vocal-fold growl for a real dinosaur roar.
  struct VoiceSpec {
    int semitone;
    float baseDur;
    float subMix;
    float scoop;
    float growlHz;
    float growlDepth;
    float f1Lo;
    float f1Hi;
    float f2Lo;
    float f2Hi;
    float breathAmp;
    float vibHz;
  };
  static const VoiceSpec kVoices[audio::kDinoRoarCount] = {
      // 0: T-Rex (C) - colossal chesty bass roar
      {0, 0.72f, 0.62f, 0.14f, 25.0f, 0.56f, 240.0f, 440.0f, 620.0f, 1180.0f, 0.28f, 4.8f},
      // 1: Brontosaurus (D) - deep booming horn-roar
      {2, 0.70f, 0.52f, 0.11f, 22.0f, 0.44f, 260.0f, 460.0f, 660.0f, 1220.0f, 0.22f, 4.6f},
      // 2: Triceratops (E) - bold brassy snarl-roar
      {4, 0.66f, 0.42f, 0.12f, 29.0f, 0.50f, 290.0f, 520.0f, 740.0f, 1360.0f, 0.25f, 5.4f},
      // 3: Stegosaurus (F) - woody resonant beast roar
      {5, 0.64f, 0.34f, 0.10f, 32.0f, 0.45f, 320.0f, 560.0f, 800.0f, 1440.0f, 0.22f, 5.6f},
      // 4: Ankylosaurus (G) - punchy guttural bark-roar
      {7, 0.62f, 0.28f, 0.11f, 34.0f, 0.48f, 350.0f, 600.0f, 860.0f, 1540.0f, 0.23f, 5.8f},
      // 5: Parasaurolophus (A) - resonant musical crest-horn roar
      {9, 0.60f, 0.18f, 0.09f, 28.0f, 0.34f, 380.0f, 640.0f, 940.0f, 1660.0f, 0.18f, 6.0f},
      // 6: Pterodactyl (B) - fierce soaring melodic screech-roar
      {11, 0.58f, 0.10f, 0.13f, 38.0f, 0.40f, 420.0f, 720.0f, 1080.0f, 1900.0f, 0.24f, 6.6f},
      // 7: Baby Dino (C+1) - punchy chirpy rawr!
      {12, 0.54f, 0.08f, 0.13f, 42.0f, 0.40f, 460.0f, 780.0f, 1180.0f, 2060.0f, 0.19f, 6.8f},
  };

  int idx = ((index % audio::kDinoRoarCount) + audio::kDinoRoarCount) % audio::kDinoRoarCount;
  int oct = clampDinoOctave(octaveOffset);
  const VoiceSpec& v = kVoices[idx];

  const int midi = kDinoBaseRootMidi + oct * 12 + v.semitone;
  const float f0 = midiHz(midi);
  // Deeper octaves linger heavier; higher octaves stay snappy and chirpy.
  const float dur = clampf(v.baseDur * (1.0f - oct * 0.11f), 0.42f, 0.90f);
  const float formantScale = std::pow(2.0f, oct * 0.32f);
  const float growlScale = std::pow(2.0f, oct * 0.22f);
  const float extraGrit = oct < 0 ? static_cast<float>(-oct) * 0.10f : 0.0f;

  const int n = static_cast<int>(dur * SR);
  Buf b(static_cast<size_t>(n) + 1, 0.0f);

  std::mt19937 noiseEng{static_cast<unsigned>(9001 + idx * 137 + (oct + 3) * 997)};
  std::uniform_real_distribution<float> noiseDist{-1.0f, 1.0f};

  float phase = 0.0f;
  float detunePhase = 0.0f;
  float subPhase = 0.0f;
  float oct2Phase = 0.0f;
  float f1Lp = 0.0f, f1Bp = 0.0f;
  float f2Lp = 0.0f, f2Bp = 0.0f;
  float nLp = 0.0f, nBp = 0.0f;

  const float scoopDepth = clampf(v.scoop + (oct < 0 ? 0.03f * (-oct) : 0.0f), 0.06f, 0.22f);
  const float tailDropAmt = oct < 0 ? 0.085f : 0.055f;
  const float growlDepth = clampf(v.growlDepth + extraGrit, 0.25f, 0.72f);
  const float growlHz1 = v.growlHz * growlScale;
  const float growlHz2 = growlHz1 * 1.37f;  // inharmonic pair for organic beast rattle
  // For ultra-deep octaves (< 115 Hz), reinforce the 2nd harmonic so laptop
  // speakers still reproduce the exact musical pitch clearly with huge rumble.
  const float upperHarmBoost = clampf((130.0f - f0) / 100.0f, 0.0f, 0.65f);
  const float subMix = (f0 > 70.0f) ? v.subMix : v.subMix * 0.45f;

  for (int i = 0; i < n; ++i) {
    float t = static_cast<float>(i) / SR;
    // Expressive roar pitch contour: fierce scoop up into exact scale note,
    // steady resonant body, and a growling breath release at the tail.
    float scoop = 1.0f - scoopDepth * std::exp(-t * (oct < 0 ? 24.0f : 34.0f));
    float tailDrop = (t > dur * 0.68f) ? (1.0f - tailDropAmt * ((t - dur * 0.68f) / (dur * 0.32f))) : 1.0f;
    float vibAmt = clampf((t - 0.09f) / 0.16f, 0.0f, 1.0f);
    float vib = 1.0f + 0.010f * vibAmt * std::sin(TWO_PI * v.vibHz * t);
    float f = f0 * scoop * tailDrop * vib;

    float growlEnv = 0.35f + 0.65f * std::exp(-t * 1.9f);
    float gWave = 0.65f * std::sin(TWO_PI * growlHz1 * t) + 0.35f * std::sin(TWO_PI * growlHz2 * t);
    float rattle = 1.0f - growlDepth * growlEnv * clampf(0.5f + 0.5f * gWave, 0.0f, 1.0f);

    phase += f / SR;
    detunePhase += (f * 1.0085f) / SR;
    subPhase += (f * 0.5f) / SR;
    oct2Phase += (f * 2.0f) / SR;
    float phRasp = phase + 0.014f * growlDepth * growlEnv * gWave;

    // Glottal waveform: gritty dual sawtooth + sub-octave chest + low-end clarity harmonic.
    float core = 0.60f * osc(WaveShape::Saw, phRasp) + 0.40f * osc(WaveShape::Saw, detunePhase);
    float sub = 0.55f * osc(WaveShape::Saw, subPhase) + 0.45f * std::sin(TWO_PI * subPhase);
    float harm2 = osc(WaveShape::Saw, oct2Phase) * 0.55f + std::sin(TWO_PI * oct2Phase) * 0.45f;
    float raw = (core + subMix * sub + upperHarmBoost * harm2) * rattle;

    // Mouth-opening curve ("RRR-AAAHH-ooh") driving dual vocal-tract formants.
    float open = std::sin(clampf(t / (dur * 0.64f), 0.0f, 1.0f) * PI_F);

    // Formant 1 (deep chest/throat cavity).
    float fc1 = clampf(lerpf(v.f1Lo, v.f1Hi, open) * formantScale, 150.0f, 1600.0f);
    float fsv1 = 2.0f * std::sin(PI_F * fc1 / SR);
    f1Lp += fsv1 * f1Bp;
    float f1Hp = raw - f1Lp - 0.50f * f1Bp;
    f1Bp += fsv1 * f1Hp;

    // Formant 2 (open-jaw roaring snarl cavity).
    float fc2 = clampf(lerpf(v.f2Lo, v.f2Hi, open) * formantScale, 360.0f, 3800.0f);
    float fsv2 = 2.0f * std::sin(PI_F * fc2 / SR);
    f2Lp += fsv2 * f2Bp;
    float f2Hp = raw - f2Lp - 0.42f * f2Bp;
    f2Bp += fsv2 * f2Hp;

    float voiced = f1Bp * 0.58f + f1Lp * 0.34f + f2Bp * 0.68f;

    // Pitch anchor keeps melodies unmistakably readable across all 5 octaves.
    float anchor = std::sin(TWO_PI * phase) * 0.16f + osc(WaveShape::Tri, oct2Phase) * (0.08f + upperHarmBoost * 0.14f);

    // Breathy roaring snarl air sculpted by the open-jaw formant + throat rattle.
    float nx = noiseDist(noiseEng);
    float nfsv = 2.0f * std::sin(PI_F * clampf(fc2 * 1.15f, 320.0f, 4400.0f) / SR);
    nLp += nfsv * nBp;
    float nHp = nx - nLp - 0.52f * nBp;
    nBp += nfsv * nHp;
    float breathEnv = std::exp(-t * 2.8f) * (0.45f + 0.55f * open);
    float breath = nBp * (v.breathAmp + extraGrit * 0.25f) * breathEnv * rattle;

    float e = env(t, dur, oct < 0 ? 0.032f : 0.022f, 0.18f) * std::exp(-(oct < 0 ? 0.85f : 1.15f) * t);
    float sample = (voiced * 0.72f + anchor + breath) * e;
    b[i] = std::tanh(sample * 1.38f) * 0.80f;
  }
  return b;
}

Buf makeNote(int index) {
  // C major pentatonic across two octaves starting at C4.
  static const int pent[] = {0, 2, 4, 7, 9};
  int midi = 60 + 12 * (index / 5) + pent[index % 5];
  Buf b(static_cast<size_t>(0.9f * SR), 0.0f);
  addTone(b, 0, 0.85f, midiHz(midi), WaveShape::Bell, 0.45f, 0.004f, 0.3f, 4.0f);
  return b;
}

// ---------------------------------------------------------------------------
// Songs
// ---------------------------------------------------------------------------

struct SongPreset {
  const char* name;
  float bpm;
  int rootMidi;
  bool minor;
  WaveShape lead;
  std::array<int, 4> progression;  // scale degrees, one chord per bar
  unsigned seed;
  bool clap;
};

const SongPreset kSongs[] = {
    {"Bubble Pop", 128.0f, 60, false, WaveShape::Square, {0, 4, 5, 3}, 11u, true},
    {"Crown Jewel", 122.0f, 57, true, WaveShape::Saw, {0, 5, 2, 6}, 23u, false},
    {"Sparkle Dance", 134.0f, 65, false, WaveShape::Tri, {0, 3, 5, 4}, 37u, true},
    {"Royal Ball", 112.0f, 67, false, WaveShape::Bell, {0, 5, 3, 4}, 51u, false},
};
constexpr int kSongCount = static_cast<int>(sizeof(kSongs) / sizeof(kSongs[0]));
constexpr int kBars = 8;
constexpr int kStepsPerBar = 16;
constexpr float kDinoGrooveBpm = 116.0f;

struct RenderedSong {
  std::vector<unsigned char> wav;  // full RIFF file, kept alive for the stream
  float seconds = 0.0f;
};

int scaleNote(const SongPreset& p, int degree) {
  static const int major[] = {0, 2, 4, 5, 7, 9, 11};
  static const int minor[] = {0, 2, 3, 5, 7, 8, 10};
  const int* sc = p.minor ? minor : major;
  int oct = degree / 7;
  int d = degree % 7;
  if (d < 0) {
    d += 7;
    oct -= 1;
  }
  return p.rootMidi + oct * 12 + sc[d];
}

int pentNote(const SongPreset& p, int index) {
  static const int majorPent[] = {0, 1, 2, 4, 5};
  static const int minorPent[] = {0, 2, 3, 4, 6};
  const int* pent = p.minor ? minorPent : majorPent;
  int oct = index / 5;
  int d = index % 5;
  if (d < 0) {
    d += 5;
    oct -= 1;
  }
  return scaleNote(p, pent[d] + oct * 7);
}

std::vector<unsigned char> wrapWav(const std::vector<int16_t>& stereo) {
  const uint32_t dataBytes = static_cast<uint32_t>(stereo.size() * sizeof(int16_t));
  std::vector<unsigned char> out(44 + dataBytes);
  auto put32 = [&](size_t at, uint32_t v) { std::memcpy(&out[at], &v, 4); };
  auto put16 = [&](size_t at, uint16_t v) { std::memcpy(&out[at], &v, 2); };
  std::memcpy(&out[0], "RIFF", 4);
  put32(4, 36 + dataBytes);
  std::memcpy(&out[8], "WAVE", 4);
  std::memcpy(&out[12], "fmt ", 4);
  put32(16, 16);
  put16(20, 1);
  put16(22, 2);
  put32(24, SR);
  put32(28, SR * 2 * 2);
  put16(32, 4);
  put16(34, 16);
  std::memcpy(&out[36], "data", 4);
  put32(40, dataBytes);
  std::memcpy(&out[44], stereo.data(), dataBytes);
  return out;
}

RenderedSong renderSong(const SongPreset& p) {
  const float beatDur = 60.0f / p.bpm;
  const float stepDur = beatDur / 4.0f;
  const int totalSteps = kBars * kStepsPerBar;
  const float seconds = totalSteps * stepDur;
  const size_t n = static_cast<size_t>(seconds * SR);

  Buf drums(n, 0.0f), bass(n, 0.0f), chords(n, 0.0f), lead(n, 0.0f), hats(n, 0.0f);
  std::mt19937 eng{p.seed};
  auto rnd = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(eng); };
  auto rndi = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(eng); };
  auto stepStart = [&](int step) { return static_cast<int>(step * stepDur * SR); };

  // Drums: four-on-the-floor, backbeat, straight 8th hats.
  for (int bar = 0; bar < kBars; ++bar) {
    for (int s = 0; s < kStepsPerBar; ++s) {
      int step = bar * kStepsPerBar + s;
      if (s % 4 == 0) addKick(drums, stepStart(step), 0.95f);
      if (bar % 2 == 1 && s == 14) addKick(drums, stepStart(step), 0.6f);
      if (s == 4 || s == 12) {
        if (p.clap) addClap(drums, stepStart(step), 0.8f);
        else addSnare(drums, stepStart(step), 0.8f);
      }
      if (s % 2 == 0) addHat(hats, stepStart(step), 0.22f, false);
      if (s == 6 || s == 14) addHat(hats, stepStart(step), 0.18f, true);
      if (bar == kBars - 1 && s >= 12) addHat(hats, stepStart(step) + static_cast<int>(stepDur * 0.5f * SR), 0.15f, false);
    }
  }

  // Bass and chords follow the progression (repeats every 4 bars).
  for (int bar = 0; bar < kBars; ++bar) {
    int degree = p.progression[bar % 4];
    int root = scaleNote(p, degree) - 24;
    int fifth = scaleNote(p, degree + 4) - 24;
    for (int s = 0; s < kStepsPerBar; s += 2) {
      int note = (s == 6 || s == 14) ? fifth : root;
      if (s == 12 && bar % 4 == 3) note = root + 12;
      addTone(bass, stepStart(bar * kStepsPerBar + s), stepDur * 1.8f, midiHz(note), WaveShape::Saw, 0.42f, 0.004f,
              0.05f, 3.5f, 0, 0, 900.0f, 0.003f);
      addTone(bass, stepStart(bar * kStepsPerBar + s), stepDur * 1.8f, midiHz(note), WaveShape::Sine, 0.3f, 0.004f, 0.05f,
              3.0f);
    }
    int triad[3] = {scaleNote(p, degree), scaleNote(p, degree + 2), scaleNote(p, degree + 4)};
    // Keep the voicing in a tight range so chords never leap around.
    for (int& m : triad) {
      while (m > p.rootMidi + 11) m -= 12;
      while (m < p.rootMidi) m += 12;
    }
    for (int s = 2; s < kStepsPerBar; s += 4) {
      for (int m : triad)
        addTone(chords, stepStart(bar * kStepsPerBar + s), stepDur * 1.6f, midiHz(m), WaveShape::Saw, 0.13f, 0.005f,
                0.08f, 6.0f, 0, 0, 2200.0f, 0.006f);
    }
    for (int m : triad)
      addTone(chords, stepStart(bar * kStepsPerBar), stepDur * kStepsPerBar, midiHz(m + 12), WaveShape::Tri, 0.05f,
              0.3f, 0.3f, 0, 5.0f, 0.004f, 1600.0f, 0.004f);
  }

  // Lead melody: two 2-bar motifs arranged A A B A.
  struct Note {
    int step, len, pent;
  };
  auto makeMotif = [&](int bars) {
    std::vector<Note> notes;
    static const char* rhythms[] = {"x.x.xx.xx.x.x...", "x..xx.x.x.x.xx..", "xx.x..x.xx.x.x..", "x.x.x.xxx...x.x."};
    int pent = rndi(4, 7);
    for (int bar = 0; bar < bars; ++bar) {
      const char* rhythm = rhythms[rndi(0, 3)];
      for (int s = 0; s < kStepsPerBar; ++s) {
        if (rhythm[s] != 'x') continue;
        int len = 1;
        while (s + len < kStepsPerBar && rhythm[s + len] == '.') ++len;
        len = std::min(len, 4);
        if (s % 4 == 0 && rnd(0, 1) < 0.5f) pent = 5 + rndi(0, 2);  // land near the tonic on strong beats
        else pent += rndi(-2, 2);
        pent = std::clamp(pent, 2, 11);
        notes.push_back({bar * kStepsPerBar + s, len, pent});
      }
    }
    return notes;
  };
  std::vector<Note> motifA = makeMotif(2), motifB = makeMotif(2);
  const std::vector<Note>* arrangement[4] = {&motifA, &motifA, &motifB, &motifA};
  for (int section = 0; section < 4; ++section) {
    int offset = section * 2 * kStepsPerBar;
    for (const Note& nt : *arrangement[section]) {
      int midi = pentNote(p, nt.pent) + 12;
      float dur = stepDur * nt.len * 0.95f;
      float amp = (p.lead == WaveShape::Bell) ? 0.34f : 0.22f;
      addTone(lead, stepStart(offset + nt.step), dur, midiHz(midi), p.lead, amp, 0.004f, 0.06f,
              p.lead == WaveShape::Bell ? 3.0f : 1.2f, 5.5f, 0.004f, 3800.0f, 0.004f);
      if (p.lead != WaveShape::Bell)
        addTone(lead, stepStart(offset + nt.step), dur, midiHz(midi + 12), WaveShape::Sine, 0.06f, 0.004f, 0.06f, 2.0f);
    }
  }

  // Mix down with a side-chain pump on the tonal parts and a little stereo width.
  std::vector<int16_t> stereo(n * 2);
  for (size_t i = 0; i < n; ++i) {
    float t = static_cast<float>(i) / SR;
    float sinceBeat = std::fmod(t, beatDur);
    float pump = 1.0f - 0.45f * std::exp(-sinceBeat * 14.0f);
    float tonal = (bass[i] + chords[i]) * pump;
    float leadS = lead[i];
    float left = drums[i] + hats[i] * 0.8f + tonal + leadS * 1.05f + chords[i] * 0.15f;
    float right = drums[i] + hats[i] * 1.2f + tonal + leadS * 0.85f + chords[i] * 0.15f;
    // Fade edges slightly so the loop point never clicks.
    float edge = std::min(1.0f, std::min(t * 20.0f, (seconds - t) * 20.0f));
    left = std::tanh(left * 1.1f) * edge;
    right = std::tanh(right * 1.1f) * edge;
    stereo[i * 2] = static_cast<int16_t>(clampf(left, -1.0f, 1.0f) * 30000.0f);
    stereo[i * 2 + 1] = static_cast<int16_t>(clampf(right, -1.0f, 1.0f) * 30000.0f);
  }
  RenderedSong out;
  out.wav = wrapWav(stereo);
  out.seconds = seconds;
  return out;
}

RenderedSong renderDinoGroove() {
  const float beatDur = 60.0f / kDinoGrooveBpm;
  const float stepDur = beatDur / 4.0f;
  const int bars = 4;
  const int totalSteps = bars * kStepsPerBar;
  const float seconds = totalSteps * stepDur;
  const size_t n = static_cast<size_t>(seconds * SR);

  Buf drums(n, 0.0f), perc(n, 0.0f), bass(n, 0.0f);
  auto stepStart = [&](int step) { return static_cast<int>(step * stepDur * SR); };

  // Warm prehistoric tribal log-drum + bongo + marimba pulse in C major so any
  // dino scale key fits right into the groove.
  const int bassNotes[4] = {48, 48, 45, 43};  // C3, C3, A2, G2
  for (int bar = 0; bar < bars; ++bar) {
    int bMidi = bassNotes[bar];
    for (int s = 0; s < kStepsPerBar; ++s) {
      int step = bar * kStepsPerBar + s;
      int at = stepStart(step);
      // Soft earthy stomp-kick on 1 and 3, plus a playful bounce on 3.5.
      if (s == 0 || s == 8) addKick(drums, at, 0.72f);
      if ((bar % 2 == 1) && s == 14) addKick(drums, at, 0.45f);
      // Warm pitched jungle bongos (C3 and G3).
      if (s == 4 || s == 12) {
        addTone(perc, at, 0.16f, midiHz(55), WaveShape::Tri, 0.34f, 0.002f, 0.08f, 16.0f);
        addTone(perc, at, 0.10f, midiHz(67), WaveShape::Sine, 0.14f, 0.001f, 0.05f, 22.0f);
      }
      if (s == 6 || s == 10 || (bar == 3 && s == 14)) {
        addTone(perc, at, 0.14f, midiHz(48), WaveShape::Tri, 0.28f, 0.002f, 0.07f, 18.0f);
      }
      // Gentle leafy shaker on 8ths.
      if (s % 2 == 0) {
        addNoise(perc, at, 0.05f, (s % 4 == 2) ? 0.14f : 0.09f, 0.002f, 0.025f, 7500.0f, 4500.0f, 3000.0f, 38.0f);
      }
      // Subtle wooden marimba root-fifth pulse so the roars shine on top.
      if (s == 0 || s == 6 || s == 8 || s == 12) {
        int m = (s == 6 || s == 12) ? bMidi + 7 : bMidi;
        addTone(bass, at, stepDur * 1.8f, midiHz(m), WaveShape::Tri, 0.20f, 0.004f, 0.12f, 6.0f);
        addTone(bass, at, stepDur * 1.1f, midiHz(m + 12), WaveShape::Bell, 0.06f, 0.003f, 0.08f, 10.0f);
      }
    }
  }

  std::vector<int16_t> stereo(n * 2);
  for (size_t i = 0; i < n; ++i) {
    float t = static_cast<float>(i) / SR;
    float edge = std::min(1.0f, std::min(t * 20.0f, (seconds - t) * 20.0f));
    float left = (drums[i] * 0.85f + perc[i] * 0.95f + bass[i] * 0.85f) * edge;
    float right = (drums[i] * 0.85f + perc[i] * 0.75f + bass[i] * 0.95f) * edge;
    left = std::tanh(left * 1.05f);
    right = std::tanh(right * 1.05f);
    stereo[i * 2] = static_cast<int16_t>(clampf(left, -1.0f, 1.0f) * 28000.0f);
    stereo[i * 2 + 1] = static_cast<int16_t>(clampf(right, -1.0f, 1.0f) * 28000.0f);
  }
  RenderedSong out;
  out.wav = wrapWav(stereo);
  out.seconds = seconds;
  return out;
}

// ---------------------------------------------------------------------------
// Runtime state
// ---------------------------------------------------------------------------

struct SoundPool {
  Sound base{};
  std::array<Sound, kAliases> aliases{};
  int next = 0;
  bool valid = false;
};

bool g_ready = false;
bool g_inited = false;
std::array<SoundPool, static_cast<size_t>(Sfx::Count)> g_sfx;
std::array<SoundPool, kNoteCount> g_notes;
std::array<std::array<SoundPool, audio::kDinoRoarCount>, kDinoOctaveCount> g_dinoRoars;
std::array<RenderedSong, kSongCount> g_songs;
std::array<Music, kSongCount> g_music{};
std::array<bool, kSongCount> g_musicValid{};
RenderedSong g_dinoGroove;
Music g_dinoGrooveMusic{};
bool g_dinoGrooveValid = false;
bool g_dinoGrooveActive = false;
int g_current = -1;
float g_clock = 0.0f;
int g_lastBeat = -1;
bool g_onBeat = false;
float g_songVolume = 0.8f;

SoundPool makePool(const Buf& mono) {
  SoundPool pool;
  if (!g_ready) return pool;
  std::vector<int16_t> pcm = toPcm16(mono);
  Wave w{};
  w.frameCount = static_cast<unsigned int>(pcm.size());
  w.sampleRate = SR;
  w.sampleSize = 16;
  w.channels = 1;
  w.data = pcm.data();
  pool.base = LoadSoundFromWave(w);  // copies the data
  pool.valid = pool.base.frameCount > 0;
  for (auto& a : pool.aliases) a = LoadSoundAlias(pool.base);
  return pool;
}

void playPool(SoundPool& pool, float volume, float pitch) {
  if (!pool.valid) return;
  Sound& s = pool.aliases[pool.next];
  pool.next = (pool.next + 1) % kAliases;
  SetSoundVolume(s, clampf(volume, 0.0f, 1.0f));
  SetSoundPitch(s, clampf(pitch, 0.25f, 4.0f));
  PlaySound(s);
}

void unloadPool(SoundPool& pool) {
  if (!pool.valid) return;
  for (auto& a : pool.aliases) UnloadSoundAlias(a);
  UnloadSound(pool.base);
  pool.valid = false;
}

}  // namespace

namespace audio {

void init() {
  if (g_inited) return;
  g_inited = true;
  InitAudioDevice();
  g_ready = IsAudioDeviceReady();
  if (!g_ready) TraceLog(LOG_WARNING, "PARADE: no audio device, running silent");
  for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) g_sfx[i] = makePool(makeSfx(static_cast<Sfx>(i)));
  for (int i = 0; i < kNoteCount; ++i) g_notes[i] = makePool(makeNote(i));
  for (int oct = kDinoOctaveMin; oct <= kDinoOctaveMax; ++oct) {
    int bank = dinoOctaveBankIndex(oct);
    for (int i = 0; i < audio::kDinoRoarCount; ++i) g_dinoRoars[bank][i] = makePool(makeDinoRoar(i, oct));
  }
  for (int i = 0; i < kSongCount; ++i) {
    g_songs[i] = renderSong(kSongs[i]);
    if (g_ready) {
      g_music[i] = LoadMusicStreamFromMemory(".wav", g_songs[i].wav.data(), static_cast<int>(g_songs[i].wav.size()));
      g_musicValid[i] = g_music[i].frameCount > 0;
      if (g_musicValid[i]) {
        g_music[i].looping = true;
        SetMusicVolume(g_music[i], g_songVolume);
      }
    }
  }
  g_dinoGroove = renderDinoGroove();
  if (g_ready) {
    g_dinoGrooveMusic =
        LoadMusicStreamFromMemory(".wav", g_dinoGroove.wav.data(), static_cast<int>(g_dinoGroove.wav.size()));
    g_dinoGrooveValid = g_dinoGrooveMusic.frameCount > 0;
    if (g_dinoGrooveValid) {
      g_dinoGrooveMusic.looping = true;
      SetMusicVolume(g_dinoGrooveMusic, g_songVolume * 0.75f);
    }
  }
}

void shutdown() {
  if (!g_inited) return;
  stopSong();
  for (auto& p : g_sfx) unloadPool(p);
  for (auto& p : g_notes) unloadPool(p);
  for (auto& bank : g_dinoRoars)
    for (auto& p : bank) unloadPool(p);
  for (int i = 0; i < kSongCount; ++i)
    if (g_musicValid[i]) UnloadMusicStream(g_music[i]);
  if (g_dinoGrooveValid) {
    UnloadMusicStream(g_dinoGrooveMusic);
    g_dinoGrooveValid = false;
  }
  if (g_ready) CloseAudioDevice();
  g_ready = false;
  g_inited = false;
}

bool ready() { return g_ready; }

void play(Sfx s, float volume, float pitch) {
  if (s == Sfx::Count) return;
  playPool(g_sfx[static_cast<size_t>(s)], volume, pitch);
}

void playNote(int index, float volume) {
  index %= kNoteCount;
  if (index < 0) index += kNoteCount;
  playPool(g_notes[index], volume, 1.0f);
}

void playLetter(int codepoint, float volume) {
  int c = codepoint;
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c >= 'A' && c <= 'Z') playNote((c - 'A') % kNoteCount, volume);
  else if (c >= '0' && c <= '9') playNote(c - '0', volume);
  else playNote(std::abs(c) % kNoteCount, volume);
}

void playDinoRoar(int scaleIndex, float volume, float pitchMult, int octaveOffset) {
  int idx = ((scaleIndex % kDinoRoarCount) + kDinoRoarCount) % kDinoRoarCount;
  int bank = dinoOctaveBankIndex(octaveOffset);
  playPool(g_dinoRoars[bank][idx], volume, pitchMult);
}

void startDinoGroove() {
  if (g_dinoGrooveActive) return;
  stopSong();
  g_dinoGrooveActive = true;
  g_clock = 0.0f;
  g_lastBeat = -1;
  if (g_dinoGrooveValid) {
    SetMusicVolume(g_dinoGrooveMusic, g_songVolume * 0.75f);
    PlayMusicStream(g_dinoGrooveMusic);
  }
}

void stopDinoGroove() {
  if (g_dinoGrooveActive && g_dinoGrooveValid) StopMusicStream(g_dinoGrooveMusic);
  g_dinoGrooveActive = false;
  g_clock = 0.0f;
  g_lastBeat = -1;
}

bool dinoGroovePlaying() { return g_dinoGrooveActive; }

int songCount() { return kSongCount; }
const char* songName(int index) { return kSongs[((index % kSongCount) + kSongCount) % kSongCount].name; }
int currentSong() { return g_current; }

void playSong(int index) {
  index = ((index % kSongCount) + kSongCount) % kSongCount;
  if (g_current == index) return;
  stopSong();
  g_current = index;
  g_clock = 0.0f;
  g_lastBeat = -1;
  if (g_musicValid[index]) {
    SetMusicVolume(g_music[index], g_songVolume);
    PlayMusicStream(g_music[index]);
  }
}

void stopSong() {
  if (g_current >= 0 && g_musicValid[g_current]) StopMusicStream(g_music[g_current]);
  if (g_dinoGrooveActive && g_dinoGrooveValid) StopMusicStream(g_dinoGrooveMusic);
  g_current = -1;
  g_dinoGrooveActive = false;
  g_clock = 0.0f;
  g_lastBeat = -1;
}

void setSongVolume(float v) {
  g_songVolume = clampf(v, 0.0f, 1.0f);
  if (g_current >= 0 && g_musicValid[g_current]) SetMusicVolume(g_music[g_current], g_songVolume);
  if (g_dinoGrooveActive && g_dinoGrooveValid) SetMusicVolume(g_dinoGrooveMusic, g_songVolume * 0.75f);
}

void update(float dt) {
  g_onBeat = false;
  if (g_dinoGrooveActive) {
    if (g_dinoGrooveValid) {
      UpdateMusicStream(g_dinoGrooveMusic);
      g_clock = GetMusicTimePlayed(g_dinoGrooveMusic);
    } else {
      float len = g_dinoGroove.seconds;
      g_clock = len > 0.0f ? std::fmod(g_clock + dt, len) : g_clock + dt;
    }
    int b = beatIndex();
    if (b != g_lastBeat) {
      g_onBeat = true;
      g_lastBeat = b;
    }
    return;
  }
  if (g_current < 0) return;
  if (g_musicValid[g_current]) {
    UpdateMusicStream(g_music[g_current]);
    g_clock = GetMusicTimePlayed(g_music[g_current]);
  } else {
    // With --mute the songs are never rendered, so guard the loop length:
    // fmod by zero gives NaN and every beat-driven drawing disappears.
    float len = g_songs[g_current].seconds;
    g_clock = len > 0.0f ? std::fmod(g_clock + dt, len) : g_clock + dt;
  }
  int b = beatIndex();
  if (b != g_lastBeat) {
    g_onBeat = true;
    g_lastBeat = b;
  }
}

float songBpm() {
  if (g_dinoGrooveActive) return kDinoGrooveBpm;
  return g_current >= 0 ? kSongs[g_current].bpm : 120.0f;
}
float beat() { return g_clock * songBpm() / 60.0f; }
float beatPhase() {
  float b = beat();
  return b - std::floor(b);
}
int beatIndex() { return static_cast<int>(std::floor(beat())); }
bool onBeatThisFrame() { return g_onBeat; }

}  // namespace audio
