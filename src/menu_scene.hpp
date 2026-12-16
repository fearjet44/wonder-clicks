#pragma once

#include "big_text.hpp"
#include "celebration.hpp"
#include "dinosaurs.hpp"
#include "particles.hpp"
#include "princess.hpp"
#include "scene.hpp"
#include "vehicles.hpp"

#include <vector>

class MenuScene : public Scene {
 public:
  void enter() override;
  void update(const FrameInput& in) override;
  void draw(const FrameInput& in) override;
  void onKey(int key) override;
  void onChar(int codepoint) override;
  void onClick(Vector2 pos) override;
  void onName(const std::string& name, NameTheme theme) override;
  int cursorStyle() const override { return CURSOR_STAR; }

 private:
  struct Button {
    Rectangle rect;
    Color color;
    const char* title;
    const char* subtitle;
    float grow = 0.0f;  // 0..1 hover/selection animation
  };
  void select(int index, bool silent = false);
  void confirm();

  static constexpr int kButtonCount = 3;
  Button buttons_[kButtonCount];
  int selected_ = 0;
  float time_ = 0.0f;
  float idleSparkle_ = 0.0f;
  ParticleSystem particles_;
  BigText bigText_;
  std::vector<Vehicle> paradeCars_;
  Princess dancers_[2];
  Dinosaur paradeDino_;
  float paradeBeat_ = 0.0f;
  Celebration celebration_;
};
