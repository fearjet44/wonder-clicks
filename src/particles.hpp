#pragma once

#include "raylib.h"

#include <vector>

enum class ParticleKind { Spark, Heart, Star, Confetti, Smoke, Bubble, Note, Ring };

struct Particle {
  ParticleKind kind;
  Vector2 pos;
  Vector2 vel;
  float life;
  float maxLife;
  float size;
  float rot;
  float rotVel;
  float gravity;
  float drag;
  Color color;
};

struct EmitOptions {
  int count = 12;
  float speed = 300.0f;
  float spread = 360.0f;    // degrees of arc around `direction`
  float direction = -90.0f; // degrees, -90 is straight up
  float size = 18.0f;
  float sizeJitter = 0.5f;
  float life = 1.2f;
  float gravity = 400.0f;
  float drag = 0.8f;
  bool rainbow = false;
  Color color = WHITE;
};

class ParticleSystem {
 public:
  void emit(ParticleKind kind, Vector2 origin, const EmitOptions& opt);
  void update(float dt);
  void draw() const;
  void clear() { parts_.clear(); }
  size_t count() const { return parts_.size(); }

 private:
  std::vector<Particle> parts_;
  static constexpr size_t kMax = 2500;
};

// Convenience bursts tuned for the two worlds.
void burstSparkles(ParticleSystem& ps, Vector2 at, Color color, int count = 18);
void burstHearts(ParticleSystem& ps, Vector2 at, int count = 10);
void burstStars(ParticleSystem& ps, Vector2 at, int count = 12);
void burstConfetti(ParticleSystem& ps, Vector2 at, int count = 60);
void burstNotes(ParticleSystem& ps, Vector2 at, Color color, int count = 6);
void puffSmoke(ParticleSystem& ps, Vector2 at, Color color, float size = 16.0f);
void puffBubbles(ParticleSystem& ps, Vector2 at, int count = 3);
