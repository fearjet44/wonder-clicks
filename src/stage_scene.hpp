#pragma once

#include "big_text.hpp"
#include "celebration.hpp"
#include "particles.hpp"
#include "princess.hpp"
#include "scene.hpp"

#include <vector>

class StageScene : public Scene {
 public:
  void enter() override;
  void update(const FrameInput& in) override;
  void draw(const FrameInput& in) override;
  void onKey(int key) override;
  void onChar(int codepoint) override;
  void onClick(Vector2 pos) override;
  void onName(const std::string& name, NameTheme theme) override;
  int cursorStyle() const override { return CURSOR_WAND; }

 private:
  struct Fan {
    float x, y;
    float phase;
    Color body;
    Color stick;
    bool armsUp;
  };

  void switchSong(int index);
  void setLead(int index);
  void stageEffect(int which, Vector2 at);
  void choreography(int beatIndex);
  void updateCelebration(float dt);
  void drawLedWall(float beat) const;
  void drawSpotlights(float beat) const;
  void drawStage(float beat) const;
  void drawCrowd(float beat) const;
  void drawHud() const;

  std::vector<Princess> dancers_;
  int lead_ = 1;
  std::vector<Fan> crowd_;
  float time_ = 0.0f;
  float lightHue_ = 300.0f;
  float flash_ = 0.0f;
  float songBanner_ = 0.0f;
  float hintTimer_ = 8.0f;
  float idleMove_ = 0.0f;
  int lastBeat_ = -1;
  int effectCounter_ = 0;
  ParticleSystem particles_;
  BigText bigText_;
  Celebration celebration_;
};
