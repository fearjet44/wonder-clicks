#pragma once

#include "big_text.hpp"
#include "celebration.hpp"
#include "particles.hpp"
#include "scene.hpp"
#include "vehicles.hpp"

#include <vector>

class RoadScene : public Scene {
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
  struct Flower {
    Vector2 pos;
    Color color;
    float size;
  };

  Vehicle& spawn(VehicleType type, float x = -1e9f, float y = -1e9f, float dir = 0.0f);
  void announce(const Vehicle& v, int codepoint);
  void honk(Vehicle& v, float volume = 1.0f);
  void updatePlayer(const FrameInput& in);
  void updateCelebration(float dt);
  void drawBackground() const;
  void drawForeground() const;

  std::vector<Vehicle> vehicles_;
  std::vector<Cloud> clouds_;
  std::vector<Flower> flowers_;
  Vehicle player_;
  float playerTargetY_ = 0.0f;
  float playerVel_ = 0.0f;
  float time_ = 0.0f;
  float smokeTimer_ = 0.0f;
  float idleSpawn_ = 0.0f;
  float hintTimer_ = 8.0f;
  float convoyDir_ = 1.0f;
  ParticleSystem particles_;
  BigText bigText_;
  Celebration celebration_;
};
