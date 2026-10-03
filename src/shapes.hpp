#pragma once

#include "raylib.h"

#include <cmath>

// Virtual canvas size. Everything is drawn in this coordinate space and the
// app scales it to whatever monitor Hyprland gives us.
constexpr int CANVAS_W = 1920;
constexpr int CANVAS_H = 1080;
constexpr float PI_F = 3.14159265358979f;

namespace palette {
inline constexpr Color SKY_TOP{96, 180, 255, 255};
inline constexpr Color SKY_BOTTOM{190, 230, 255, 255};
inline constexpr Color GRASS{96, 190, 80, 255};
inline constexpr Color GRASS_DARK{70, 160, 64, 255};
inline constexpr Color HILL{120, 200, 110, 255};
inline constexpr Color HILL_FAR{150, 215, 140, 255};
inline constexpr Color ROAD{70, 72, 82, 255};
inline constexpr Color ROAD_LINE{255, 220, 90, 255};
inline constexpr Color RIVER{70, 150, 230, 255};
inline constexpr Color RIVER_LIGHT{120, 190, 250, 255};
inline constexpr Color SUN{255, 225, 90, 255};
inline constexpr Color CLOUD{255, 255, 255, 235};
inline constexpr Color TRACK{120, 90, 70, 255};
inline constexpr Color RAIL{150, 150, 160, 255};

inline constexpr Color CANDY_PINK{255, 105, 180, 255};
inline constexpr Color HOT_PINK{255, 60, 140, 255};
inline constexpr Color LAVENDER{190, 150, 255, 255};
inline constexpr Color MINT{120, 240, 200, 255};
inline constexpr Color LEMON{255, 240, 120, 255};
inline constexpr Color PEACH{255, 190, 150, 255};
inline constexpr Color SKY_BLUE{120, 200, 255, 255};
inline constexpr Color GOLDEN{255, 200, 50, 255};
inline constexpr Color CORAL{255, 120, 100, 255};
inline constexpr Color GRAPE{130, 70, 200, 255};
inline constexpr Color NIGHT{20, 12, 40, 255};
inline constexpr Color NIGHT_LIGHT{60, 30, 100, 255};
inline constexpr Color INK{40, 40, 60, 255};
inline constexpr Color SNOW{250, 250, 255, 255};
}  // namespace palette

// Deterministic-enough randomness helpers (one global engine is plenty here).
float frand(float lo, float hi);
int irand(int lo, int hi);  // inclusive
bool chance(float probability);

Color withAlpha(Color c, float alpha01);
Color mix(Color a, Color b, float t);
Color brighten(Color c, float amount);
Color darken(Color c, float amount);
Color hsv(float hueDeg, float sat, float val);
Color rainbow(float t);  // t in [0,1) walks the hue wheel
Color randomCandyColor();

float clampf(float v, float lo, float hi);
float lerpf(float a, float b, float t);
float easeOutBack(float t);
float easeOutCubic(float t);
float pulse(float t, float period);  // 0..1 triangle wave

void drawStar(Vector2 center, float outerR, float innerR, float rotDeg, Color color, int points = 5);
void drawHeart(Vector2 center, float size, Color color);
void drawCrown(Vector2 baseCenter, float width, float height, Color color, Color jewel);
void drawCloud(Vector2 center, float size, Color color);
void drawSparkle(Vector2 center, float size, float rotDeg, Color color);
void drawMusicNote(Vector2 center, float size, Color color);
void drawSoftGlow(Vector2 center, float radius, Color color);
void drawRoundedRect(Rectangle r, float radius, Color color);
void drawEye(Vector2 center, float r, Color iris, float lookX = 0.0f);
void drawSmile(Vector2 center, float radius, float thickness, Color color);
void drawFlatText(const char* text, Vector2 center, float size, Color color, Color shadow);

// Local-space painter: lets each vehicle / character be described facing right
// and then mirrored or scaled for free. `ly` is measured downward (screen) and
// the origin is where the thing touches the ground.
struct Painter {
  Vector2 origin{0, 0};
  float dir = 1.0f;  // +1 faces right, -1 faces left
  float scale = 1.0f;

  Vector2 at(float lx, float ly) const { return {origin.x + dir * scale * lx, origin.y + scale * ly}; }
  float len(float v) const { return v * scale; }
  void rect(float lx, float ly, float w, float h, Color c) const;
  void roundRect(float lx, float ly, float w, float h, float radius, Color c) const;
  void circle(float lx, float ly, float r, Color c) const;
  void ring(float lx, float ly, float rIn, float rOut, Color c) const;
  void ellipse(float lx, float ly, float rx, float ry, Color c) const;
  void tri(Vector2 a, Vector2 b, Vector2 c, Color col) const;  // local coords, any winding
  void line(float x0, float y0, float x1, float y1, float thick, Color c) const;
};
