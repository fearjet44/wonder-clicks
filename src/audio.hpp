#pragma once

// Everything the game plays is synthesized at startup: no sample files, no
// licensing questions, and it works the same on every machine.

enum class Sfx {
  Horn,
  LowHorn,
  Siren,
  Whistle,
  BoatHorn,
  Whoosh,
  Chop,
  Rocket,
  Putt,
  Beep,
  Pop,
  Sparkle,
  Cheer,
  Jump,
  Spin,
  Click,
  Count
};

namespace audio {

void init();
void shutdown();
bool ready();

// One-shot effects. Several copies of each exist so toddlers can mash keys.
void play(Sfx s, float volume = 1.0f, float pitch = 1.0f);
// Soft bell note on a two-octave major pentatonic (index 0..11, wraps).
void playNote(int index, float volume = 1.0f);
// Maps a typed character to a note so the keyboard behaves like a xylophone.
void playLetter(int codepoint, float volume = 1.0f);

// Procedurally generated K-pop style loops for the stage.
int songCount();
const char* songName(int index);
int currentSong();
void playSong(int index);
void stopSong();
void setSongVolume(float v);
// Must be called every frame so the music stream keeps streaming.
void update(float dt);

float songBpm();
float beat();       // continuous beats since the loop started (wraps with the loop)
float beatPhase();  // 0..1 within the current beat
int beatIndex();    // whole beats since loop start
bool onBeatThisFrame();

}  // namespace audio
