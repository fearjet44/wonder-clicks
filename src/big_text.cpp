#include "big_text.hpp"

#include "font.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>

Color colorForChar(int codepoint) {
  int c = codepoint;
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  float hue = static_cast<float>((c * 47) % 360);
  return hsv(hue, 0.78f, 1.0f);
}

void BigText::show(const std::string& text, Vector2 pos, Color color, float size, float life) {
  if (items_.size() > 24) items_.erase(items_.begin());
  items_.push_back({text, pos, color, size, 0.0f, life, frand(0.0f, 6.28f)});
}

void BigText::showChar(int codepoint, Vector2 pos, Color color, float size) {
  int c = codepoint;
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c < 33 || c > 126) return;
  std::string s(1, static_cast<char>(c));
  show(s, pos, color, size);
}

void BigText::update(float dt) {
  for (Item& it : items_) it.age += dt;
  items_.erase(std::remove_if(items_.begin(), items_.end(), [](const Item& it) { return it.age >= it.life; }),
               items_.end());
}

void BigText::draw() const {
  const Font& f = bigFont();
  for (const Item& it : items_) {
    float t = it.age / it.life;
    float popIn = easeOutBack(std::min(1.0f, it.age / 0.25f));
    float fade = t > 0.6f ? 1.0f - (t - 0.6f) / 0.4f : 1.0f;
    float size = it.size * popIn;
    float wobble = std::sin(it.age * 6.0f + it.wobbleSeed) * 6.0f;
    float rise = easeOutCubic(t) * 60.0f;
    float spacing = size * 0.04f;
    Vector2 m = MeasureTextEx(f, it.text.c_str(), size, spacing);
    Vector2 origin{m.x * 0.5f, m.y * 0.5f};
    Vector2 pos{it.pos.x, it.pos.y - rise};
    Color shadow = withAlpha(darken(it.color, 0.55f), fade * 0.9f);
    Color outline = withAlpha(WHITE, fade);
    for (int dx = -1; dx <= 1; ++dx)
      for (int dy = -1; dy <= 1; ++dy)
        if (dx || dy)
          DrawTextPro(f, it.text.c_str(), {pos.x + dx * size * 0.03f, pos.y + dy * size * 0.03f}, origin, wobble,
                      size, spacing, outline);
    DrawTextPro(f, it.text.c_str(), {pos.x + size * 0.05f, pos.y + size * 0.06f}, origin, wobble, size, spacing,
                shadow);
    DrawTextPro(f, it.text.c_str(), pos, origin, wobble, size, spacing, withAlpha(it.color, fade));
  }
}
