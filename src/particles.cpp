#include "particles.hpp"

#include "shapes.hpp"

#include <algorithm>
#include <cmath>

void ParticleSystem::emit(ParticleKind kind, Vector2 origin, const EmitOptions& opt) {
  for (int i = 0; i < opt.count; ++i) {
    if (parts_.size() >= kMax) parts_.erase(parts_.begin(), parts_.begin() + static_cast<long>(kMax / 4));
    float ang = (opt.direction + frand(-opt.spread * 0.5f, opt.spread * 0.5f)) * DEG2RAD;
    float spd = opt.speed * frand(0.35f, 1.0f);
    Particle p;
    p.kind = kind;
    p.pos = origin;
    p.vel = {std::cos(ang) * spd, std::sin(ang) * spd};
    p.maxLife = opt.life * frand(0.7f, 1.3f);
    p.life = p.maxLife;
    p.size = opt.size * (1.0f + frand(-opt.sizeJitter, opt.sizeJitter));
    p.rot = frand(0.0f, 360.0f);
    p.rotVel = frand(-240.0f, 240.0f);
    p.gravity = opt.gravity;
    p.drag = opt.drag;
    p.color = opt.rainbow ? rainbow(frand(0.0f, 1.0f)) : opt.color;
    parts_.push_back(p);
  }
}

void ParticleSystem::update(float dt) {
  for (Particle& p : parts_) {
    p.life -= dt;
    p.vel.y += p.gravity * dt;
    float k = std::max(0.0f, 1.0f - p.drag * dt);
    p.vel.x *= k;
    p.vel.y *= k;
    if (p.kind == ParticleKind::Confetti) p.vel.x += std::sin(p.rot * DEG2RAD * 2.0f) * 40.0f * dt;
    p.pos.x += p.vel.x * dt;
    p.pos.y += p.vel.y * dt;
    p.rot += p.rotVel * dt;
  }
  parts_.erase(std::remove_if(parts_.begin(), parts_.end(),
                              [](const Particle& p) { return p.life <= 0.0f || p.pos.y > CANVAS_H + 100.0f; }),
               parts_.end());
}

void ParticleSystem::draw() const {
  for (const Particle& p : parts_) {
    float t = clampf(p.life / p.maxLife, 0.0f, 1.0f);
    float alpha = t < 0.3f ? t / 0.3f : 1.0f;
    Color c = withAlpha(p.color, alpha);
    switch (p.kind) {
      case ParticleKind::Spark:
        drawSparkle(p.pos, p.size * (0.4f + 0.6f * t), p.rot, c);
        break;
      case ParticleKind::Heart:
        drawHeart(p.pos, p.size * (0.6f + 0.4f * std::sin(t * PI_F)), c);
        break;
      case ParticleKind::Star:
        drawStar(p.pos, p.size, p.size * 0.45f, p.rot, c);
        break;
      case ParticleKind::Confetti: {
        float w = p.size, h = p.size * 0.45f * std::fabs(std::cos(p.rot * DEG2RAD * 3.0f)) + 2.0f;
        DrawRectanglePro({p.pos.x, p.pos.y, w, h}, {w * 0.5f, h * 0.5f}, p.rot, c);
        break;
      }
      case ParticleKind::Smoke: {
        float grow = 1.0f + (1.0f - t) * 1.6f;
        DrawCircleV(p.pos, p.size * grow, withAlpha(p.color, alpha * 0.45f * t));
        break;
      }
      case ParticleKind::Bubble:
        DrawCircleLines(static_cast<int>(p.pos.x), static_cast<int>(p.pos.y), p.size, c);
        DrawCircleV({p.pos.x - p.size * 0.3f, p.pos.y - p.size * 0.3f}, p.size * 0.2f, withAlpha(WHITE, alpha * 0.8f));
        break;
      case ParticleKind::Note:
        drawMusicNote(p.pos, p.size, c);
        break;
      case ParticleKind::Ring: {
        float r = p.size * (1.0f + (1.0f - t) * 3.0f);
        DrawRing(p.pos, r - 4.0f, r, 0.0f, 360.0f, 32, withAlpha(p.color, alpha * t));
        break;
      }
    }
  }
}

void burstSparkles(ParticleSystem& ps, Vector2 at, Color color, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 380.0f;
  o.size = 16.0f;
  o.life = 0.9f;
  o.gravity = 250.0f;
  o.color = color;
  ps.emit(ParticleKind::Spark, at, o);
  EmitOptions ring;
  ring.count = 1;
  ring.speed = 0.0f;
  ring.size = 20.0f;
  ring.life = 0.5f;
  ring.gravity = 0.0f;
  ring.color = color;
  ps.emit(ParticleKind::Ring, at, ring);
}

void burstHearts(ParticleSystem& ps, Vector2 at, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 260.0f;
  o.spread = 120.0f;
  o.size = 30.0f;
  o.life = 1.8f;
  o.gravity = -60.0f;
  o.drag = 1.2f;
  o.color = palette::HOT_PINK;
  ps.emit(ParticleKind::Heart, at, o);
  o.color = palette::CANDY_PINK;
  o.size = 20.0f;
  ps.emit(ParticleKind::Heart, at, o);
}

void burstStars(ParticleSystem& ps, Vector2 at, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 420.0f;
  o.size = 22.0f;
  o.life = 1.4f;
  o.gravity = 300.0f;
  o.rainbow = true;
  ps.emit(ParticleKind::Star, at, o);
}

void burstConfetti(ParticleSystem& ps, Vector2 at, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 650.0f;
  o.spread = 70.0f;
  o.size = 16.0f;
  o.life = 3.0f;
  o.gravity = 320.0f;
  o.drag = 1.6f;
  o.rainbow = true;
  ps.emit(ParticleKind::Confetti, at, o);
}

void burstNotes(ParticleSystem& ps, Vector2 at, Color color, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 160.0f;
  o.spread = 90.0f;
  o.size = 26.0f;
  o.life = 1.6f;
  o.gravity = -120.0f;
  o.drag = 1.0f;
  o.color = color;
  ps.emit(ParticleKind::Note, at, o);
}

void puffSmoke(ParticleSystem& ps, Vector2 at, Color color, float size) {
  EmitOptions o;
  o.count = 1;
  o.speed = 60.0f;
  o.spread = 60.0f;
  o.size = size;
  o.life = 1.3f;
  o.gravity = -90.0f;
  o.drag = 1.5f;
  o.color = color;
  ps.emit(ParticleKind::Smoke, at, o);
}

void puffBubbles(ParticleSystem& ps, Vector2 at, int count) {
  EmitOptions o;
  o.count = count;
  o.speed = 60.0f;
  o.spread = 180.0f;
  o.size = 9.0f;
  o.life = 1.0f;
  o.gravity = 60.0f;
  o.color = withAlpha(WHITE, 0.8f);
  ps.emit(ParticleKind::Bubble, at, o);
}
