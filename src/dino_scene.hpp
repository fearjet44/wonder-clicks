#pragma once

#include "big_text.hpp"
#include "celebration.hpp"
#include "dino_scale.hpp"
#include "dinosaurs.hpp"
#include "particles.hpp"
#include "scene.hpp"

#include <array>
#include <vector>

class DinoScene : public Scene {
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
  struct Cloud {
    Vector2 pos;
    float size;
    float speed;
  };
  struct QueuedRoar {
    int dinoIndex;
    float delay;
    float volume;
    bool jump;
  };

  void triggerDino(int index, int codepoint, float volume = 0.95f, bool showNoteText = true);
  void triggerChorus();
  void triggerStomp();
  void triggerVolcano(bool toggleBeat);
  void cycleScale();
  void changeOctave(int delta);
  void toggleGroove();
  void startDemoTune();
  void queueNote(int dinoIndex, float delay, float volume = 0.85f, bool jump = false);
  int hitTestPadOrDino(Vector2 pos) const;
  Rectangle padRect(int index) const;
  Rectangle volcanoHitbox() const;
  Rectangle scalePillRect() const;
  Rectangle octavePillRect() const;
  Rectangle beatPillRect() const;
  Rectangle tunePillRect() const;
  void updateCelebration(float dt);
  void drawBackground(float beat) const;
  void drawVolcano(float beat) const;
  void drawPalmTree(Vector2 base, float height, float lean, float sway) const;
  void drawScalePads() const;
  void drawHud() const;

  std::array<Dinosaur, kDinoScaleNotes> dinos_{};
  std::array<float, kDinoScaleNotes> padGlow_{};
  std::vector<Cloud> clouds_;
  std::vector<QueuedRoar> queue_;
  ParticleSystem particles_;
  BigText bigText_;
  Celebration celebration_;

  DinoScaleMode scaleMode_ = DinoScaleMode::Major;
  int octaveOffset_ = 0;
  int cursorIndex_ = 0;
  int lastDragIndex_ = -1;
  int demoIndex_ = 0;
  float time_ = 0.0f;
  float volcanoGlow_ = 0.0f;
  float shake_ = 0.0f;
  float smokeTimer_ = 0.0f;
  float idleTimer_ = 2.0f;
  float bannerTimer_ = 0.0f;
  float hintTimer_ = 7.0f;
  std::string bannerText_;
};
