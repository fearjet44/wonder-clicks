#pragma once

#include "raylib.h"

#include <string>

enum class SceneRequest { None, GoMenu, GoRoad, GoStage, Quit };

// Flavour of a kid's-name celebration (see kKidNames in app.cpp).
enum class NameTheme { Stars, Hearts };

// Per-frame input snapshot in virtual canvas coordinates.
struct FrameInput {
  Vector2 mouse{0, 0};
  bool mouseDown = false;
  float dt = 0.0f;
  float time = 0.0f;  // seconds since launch
  float idle = 0.0f;  // seconds since the last key / click / mouse move
};

enum CursorStyle { CURSOR_STAR = 0, CURSOR_WAND = 1 };

class Scene {
 public:
  virtual ~Scene() = default;

  virtual void enter() {}
  virtual void update(const FrameInput& in) = 0;
  virtual void draw(const FrameInput& in) = 0;

  // Called once per key press (raylib KEY_* codes, includes arrows/space).
  virtual void onKey(int /*key*/) {}
  // Called once per typed character (unicode codepoint, e.g. 'a', '7').
  virtual void onChar(int /*codepoint*/) {}
  // Mouse button went down at this virtual position.
  virtual void onClick(Vector2 /*pos*/) {}
  // One of the kids typed their name (already upper-cased). Easter egg time.
  virtual void onName(const std::string& /*name*/, NameTheme /*theme*/) {}
  // Scenes can ask the app to switch; the app resets this after reading it.
  SceneRequest request = SceneRequest::None;

  // Hover cursor style hint for the app's custom cursor.
  virtual int cursorStyle() const { return 0; }
};
