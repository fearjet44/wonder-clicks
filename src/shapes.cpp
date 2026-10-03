#include "shapes.hpp"

#include "font.hpp"

#include <algorithm>
#include <random>

namespace {
std::mt19937& rng() {
  static std::mt19937 engine{std::random_device{}()};
  return engine;
}
}  // namespace

float frand(float lo, float hi) {
  std::uniform_real_distribution<float> d(lo, hi);
  return d(rng());
}

int irand(int lo, int hi) {
  std::uniform_int_distribution<int> d(lo, hi);
  return d(rng());
}

bool chance(float probability) { return frand(0.0f, 1.0f) < probability; }

Color withAlpha(Color c, float alpha01) {
  c.a = static_cast<unsigned char>(clampf(alpha01, 0.0f, 1.0f) * 255.0f);
  return c;
}

Color mix(Color a, Color b, float t) {
  t = clampf(t, 0.0f, 1.0f);
  auto ch = [t](unsigned char x, unsigned char y) {
    return static_cast<unsigned char>(x + (y - x) * t);
  };
  return {ch(a.r, b.r), ch(a.g, b.g), ch(a.b, b.b), ch(a.a, b.a)};
}

Color brighten(Color c, float amount) { return mix(c, {255, 255, 255, c.a}, amount); }
Color darken(Color c, float amount) { return mix(c, {0, 0, 0, c.a}, amount); }

Color hsv(float hueDeg, float sat, float val) {
  Color c = ColorFromHSV(std::fmod(std::fmod(hueDeg, 360.0f) + 360.0f, 360.0f), sat, val);
  c.a = 255;
  return c;
}

Color rainbow(float t) { return hsv(t * 360.0f, 0.75f, 1.0f); }

Color randomCandyColor() {
  static const Color candy[] = {palette::CANDY_PINK, palette::HOT_PINK, palette::LAVENDER, palette::MINT,
                                palette::LEMON,      palette::PEACH,    palette::SKY_BLUE, palette::GOLDEN,
                                palette::CORAL,      palette::GRAPE};
  return candy[irand(0, static_cast<int>(sizeof(candy) / sizeof(candy[0])) - 1)];
}

float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }

float easeOutBack(float t) {
  const float c1 = 1.70158f;
  const float c3 = c1 + 1.0f;
  t = clampf(t, 0.0f, 1.0f);
  return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

float easeOutCubic(float t) {
  t = clampf(t, 0.0f, 1.0f);
  return 1.0f - std::pow(1.0f - t, 3.0f);
}

float pulse(float t, float period) {
  float p = std::fmod(t, period) / period;
  return p < 0.5f ? p * 2.0f : 2.0f - p * 2.0f;
}

void drawStar(Vector2 c, float outerR, float innerR, float rotDeg, Color color, int points) {
  const int n = points * 2;
  Vector2 pts[42];
  const int count = std::min(n, 40);
  for (int i = 0; i < count; ++i) {
    float r = (i % 2 == 0) ? outerR : innerR;
    // Walk the points counter-clockwise on screen (y grows downward) so the
    // fan survives raylib's back-face culling.
    float a = (rotDeg - 90.0f - 360.0f * i / count) * DEG2RAD;
    pts[i] = {c.x + std::cos(a) * r, c.y + std::sin(a) * r};
  }
  Vector2 fan[44];
  fan[0] = c;
  for (int i = 0; i < count; ++i) fan[i + 1] = pts[i];
  fan[count + 1] = pts[0];
  DrawTriangleFan(fan, count + 2, color);
}

void drawHeart(Vector2 c, float size, Color color) {
  const float r = size * 0.5f;
  DrawCircleV({c.x - r * 0.5f, c.y - r * 0.35f}, r * 0.55f, color);
  DrawCircleV({c.x + r * 0.5f, c.y - r * 0.35f}, r * 0.55f, color);
  DrawTriangle({c.x - r * 1.03f, c.y - r * 0.2f}, {c.x, c.y + r * 0.95f}, {c.x + r * 1.03f, c.y - r * 0.2f}, color);
}

void drawCrown(Vector2 base, float width, float height, Color color, Color jewel) {
  const float half = width * 0.5f;
  DrawRectangleRec({base.x - half, base.y - height * 0.45f, width, height * 0.45f}, color);
  const int spikes = 3;
  for (int i = 0; i < spikes; ++i) {
    float x0 = base.x - half + width * i / spikes;
    float x1 = x0 + width / spikes;
    float xm = (x0 + x1) * 0.5f;
    DrawTriangle({x0, base.y - height * 0.45f}, {x1, base.y - height * 0.45f}, {xm, base.y - height}, color);
    DrawCircleV({xm, base.y - height}, width * 0.07f, jewel);
  }
  DrawCircleV({base.x, base.y - height * 0.22f}, width * 0.09f, jewel);
}

void drawCloud(Vector2 c, float size, Color color) {
  DrawCircleV({c.x - size * 0.6f, c.y}, size * 0.45f, color);
  DrawCircleV({c.x - size * 0.15f, c.y - size * 0.3f}, size * 0.6f, color);
  DrawCircleV({c.x + size * 0.4f, c.y - size * 0.1f}, size * 0.5f, color);
  DrawCircleV({c.x + size * 0.8f, c.y + size * 0.1f}, size * 0.35f, color);
  DrawRectangleRec({c.x - size * 0.6f, c.y - size * 0.05f, size * 1.4f, size * 0.5f}, color);
}

void drawSparkle(Vector2 c, float size, float rotDeg, Color color) {
  drawStar(c, size, size * 0.28f, rotDeg, color, 4);
  drawStar(c, size * 0.5f, size * 0.15f, rotDeg + 45.0f, withAlpha(color, 0.7f), 4);
}

void drawMusicNote(Vector2 c, float size, Color color) {
  DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + size * 0.3f), size * 0.42f, size * 0.3f, color);
  DrawLineEx({c.x + size * 0.36f, c.y + size * 0.3f}, {c.x + size * 0.36f, c.y - size * 0.8f}, size * 0.14f, color);
  DrawLineEx({c.x + size * 0.36f, c.y - size * 0.8f}, {c.x + size * 0.85f, c.y - size * 0.55f}, size * 0.16f, color);
}

void drawSoftGlow(Vector2 c, float radius, Color color) {
  DrawCircleGradient(static_cast<int>(c.x), static_cast<int>(c.y), radius, color, withAlpha(color, 0.0f));
}

void drawRoundedRect(Rectangle r, float radius, Color color) {
  float minSide = std::min(r.width, r.height);
  float roundness = minSide > 0 ? clampf(radius * 2.0f / minSide, 0.0f, 1.0f) : 0.0f;
  DrawRectangleRounded(r, roundness, 8, color);
}

void drawEye(Vector2 c, float r, Color iris, float lookX) {
  DrawCircleV(c, r, WHITE);
  DrawCircleV({c.x + lookX * r * 0.35f, c.y + r * 0.1f}, r * 0.62f, iris);
  DrawCircleV({c.x + lookX * r * 0.35f, c.y + r * 0.1f}, r * 0.35f, palette::INK);
  DrawCircleV({c.x + lookX * r * 0.35f - r * 0.2f, c.y - r * 0.15f}, r * 0.16f, WHITE);
}

void drawSmile(Vector2 c, float radius, float thickness, Color color) {
  DrawRing(c, radius - thickness * 0.5f, radius + thickness * 0.5f, 20.0f, 160.0f, 12, color);
}

void drawFlatText(const char* text, Vector2 center, float size, Color color, Color shadow) {
  const Font& f = bigFont();
  float spacing = size * 0.05f;
  Vector2 m = MeasureTextEx(f, text, size, spacing);
  Vector2 pos{center.x - m.x * 0.5f, center.y - m.y * 0.5f};
  DrawTextEx(f, text, {pos.x + size * 0.04f, pos.y + size * 0.05f}, size, spacing, shadow);
  DrawTextEx(f, text, pos, size, spacing, color);
}

// --- Painter --------------------------------------------------------------

void Painter::rect(float lx, float ly, float w, float h, Color c) const {
  Vector2 a = at(lx, ly);
  Vector2 b = at(lx + w, ly + h);
  DrawRectangleRec({std::min(a.x, b.x), a.y, std::fabs(b.x - a.x), b.y - a.y}, c);
}

void Painter::roundRect(float lx, float ly, float w, float h, float radius, Color c) const {
  Vector2 a = at(lx, ly);
  Vector2 b = at(lx + w, ly + h);
  drawRoundedRect({std::min(a.x, b.x), a.y, std::fabs(b.x - a.x), b.y - a.y}, len(radius), c);
}

void Painter::circle(float lx, float ly, float r, Color c) const { DrawCircleV(at(lx, ly), len(r), c); }

void Painter::ring(float lx, float ly, float rIn, float rOut, Color c) const {
  DrawRing(at(lx, ly), len(rIn), len(rOut), 0.0f, 360.0f, 24, c);
}

void Painter::ellipse(float lx, float ly, float rx, float ry, Color c) const {
  Vector2 p = at(lx, ly);
  DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y), len(rx), len(ry), c);
}

void Painter::tri(Vector2 a, Vector2 b, Vector2 c, Color col) const {
  Vector2 A = at(a.x, a.y), B = at(b.x, b.y), C = at(c.x, c.y);
  // raylib wants counter-clockwise (in screen space); fix the winding so that
  // mirrored painters still render.
  float cross = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
  if (cross > 0) std::swap(B, C);
  DrawTriangle(A, B, C, col);
}

void Painter::line(float x0, float y0, float x1, float y1, float thick, Color c) const {
  DrawLineEx(at(x0, y0), at(x1, y1), len(thick), c);
}
