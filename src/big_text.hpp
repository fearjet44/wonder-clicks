#pragma once

#include "raylib.h"

#include <string>
#include <vector>

// Huge letters / words that pop in, wobble and fade. Used whenever a key is
// typed so the keyboard always talks back visibly.
class BigText {
 public:
  void show(const std::string& text, Vector2 pos, Color color, float size = 320.0f, float life = 1.6f);
  void showChar(int codepoint, Vector2 pos, Color color, float size = 320.0f);
  void update(float dt);
  void draw() const;
  void clear() { items_.clear(); }

 private:
  struct Item {
    std::string text;
    Vector2 pos;
    Color color;
    float size;
    float age;
    float life;
    float wobbleSeed;
  };
  std::vector<Item> items_;
};

// Pick a readable colour for a given codepoint so the same letter always has
// the same colour (helps the four-year-old start recognising them).
Color colorForChar(int codepoint);
