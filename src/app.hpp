#pragma once

#include "names_config.hpp"
#include "raylib.h"
#include "scene.hpp"

#include <memory>
#include <string>

struct AppOptions {
  bool windowed = false;        // start in a normal window instead of borderless fullscreen
  bool mute = false;            // skip audio entirely
  int windowWidth = 1600;
  int windowHeight = 900;
  std::string screenshotDir;    // when set: render each scene once, save PNGs, exit
  std::string startScene = "menu";
  std::string namesConfigPath;  // optional TOML override for special names
};

class App {
 public:
  explicit App(AppOptions options);
  ~App();
  int run();

 private:
  void switchTo(SceneRequest req);
  FrameInput pollInput(float dt);
  void dispatchInput(const FrameInput& in);
  void watchForNames(int codepoint);
  void updateEscHold(const FrameInput& in);
  void renderCanvas(const FrameInput& in);
  void present();
  void drawCursor(const FrameInput& in);
  void drawEscRing();
  void drawHelpOverlay();
  int runScreenshotMode();
  Vector2 toCanvas(Vector2 windowPos) const;

  AppOptions opt_;
  RenderTexture2D canvas_{};
  std::unique_ptr<Scene> scene_;
  SceneRequest current_ = SceneRequest::GoMenu;
  float time_ = 0.0f;
  float idle_ = 0.0f;
  float escHold_ = 0.0f;
  float helpTimer_ = 6.0f;  // show the parent hint briefly at launch
  Vector2 lastMouse_{-1, -1};
  NameMatcher nameMatcher_;
  bool quit_ = false;
};
