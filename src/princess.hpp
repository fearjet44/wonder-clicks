#pragma once

#include "raylib.h"

enum class HairStyle { Long, Buns, Ponytail, Bob };

struct PrincessStyle {
  const char* name;
  Color gown;
  Color gownAccent;
  Color hair;
  Color skin;
  Color crown;
  Color jewel;
  Color eyes;
  HairStyle hairStyle;
};

struct Princess {
  PrincessStyle style;
  Vector2 pos{0, 0};  // where the shoes touch the stage
  float facing = 1.0f;
  float scale = 1.0f;
  float dancePhase = 0.0f;  // offset in beats so the group isn't a copy-paste
  float jumpT = -1.0f;      // seconds into a jump, negative when grounded
  float spinT = -1.0f;      // seconds into a spin
  float poseT = -1.0f;      // seconds into a big pose
  float walkT = 0.0f;       // accumulates while moving
  bool moving = false;
  bool lead = false;
};

constexpr int kPrincessStyles = 4;
PrincessStyle princessStyle(int index);

constexpr float kJumpDuration = 0.65f;
constexpr float kSpinDuration = 0.8f;
constexpr float kPoseDuration = 1.0f;

void updatePrincess(Princess& p, float dt);
bool princessBusy(const Princess& p);
void princessJump(Princess& p);
void princessSpin(Princess& p);
void princessPose(Princess& p);
Rectangle princessBounds(const Princess& p);
Vector2 princessHeadPos(const Princess& p);

// `beat` is the continuous beat counter from the audio module.
void drawPrincess(const Princess& p, float beat);
