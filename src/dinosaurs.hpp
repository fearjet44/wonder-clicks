#pragma once

#include "raylib.h"

enum class DinoSpecies {
  TRex = 0,
  Bronto = 1,
  Triceratops = 2,
  Stego = 3,
  Ankylo = 4,
  Para = 5,
  Ptero = 6,
  Baby = 7,
  Count = 8
};

struct DinoStyle {
  DinoSpecies species;
  const char* name;
  Color body;
  Color belly;
  Color accent;
  Color keyColor;  // Boomwhacker-style rainbow color for its scale pad
  float baseScale;
};

struct Dinosaur {
  DinoStyle style;
  Vector2 pos{0, 0};      // ground anchor point
  float facing = 1.0f;    // +1 faces right, -1 faces left
  float scale = 1.0f;
  float idlePhase = 0.0f;
  float roarT = -1.0f;    // seconds into a musical roar, <0 when quiet
  float jumpT = -1.0f;    // seconds into a big jump, <0 when grounded
  float stompT = -1.0f;   // seconds into a stomp squash, <0 when idle
  bool highlighted = false;
};

constexpr int kDinoSpeciesCount = static_cast<int>(DinoSpecies::Count);
constexpr float kDinoRoarDuration = 0.65f;
constexpr float kDinoJumpDuration = 0.60f;
constexpr float kDinoStompDuration = 0.40f;

DinoStyle dinoStyle(int index);
void updateDinosaur(Dinosaur& d, float dt);
void dinoTriggerRoar(Dinosaur& d);
void dinoTriggerJump(Dinosaur& d);
void dinoTriggerStomp(Dinosaur& d);
Rectangle dinoBounds(const Dinosaur& d);
Vector2 dinoMouthPos(const Dinosaur& d);
void drawDinosaur(const Dinosaur& d, float time, float beat);
