#include "celebration.hpp"

#include "audio.hpp"
#include "shapes.hpp"

#include <algorithm>

namespace {
constexpr float kFinaleDelay = 0.45f;  // pause after the last letter before the finale
constexpr float kTail = 2.6f;          // how long the letters linger after the finale
}  // namespace

void Celebration::start(const std::string& name, NameTheme theme) {
  name_ = name;
  theme_ = theme;
  t_ = 0.0f;
  shown_ = 0;
  finaleDone_ = false;
}

Vector2 Celebration::letterPos(int index) const {
  int n = std::max(1, letterCount());
  float gap = std::min(230.0f, (CANVAS_W - 420.0f) / static_cast<float>(n));
  float x0 = CANVAS_W * 0.5f - gap * (n - 1) * 0.5f;
  return {x0 + gap * index, kCelebrationLetterY};
}

Celebration::Event Celebration::update(float dt, ParticleSystem& ps, BigText& bt) {
  if (!active()) return Event::None;
  t_ += dt;
  int n = letterCount();
  float finaleAt = n * kCelebrationLetterGap + kFinaleDelay;
  float lifeLeft = finaleAt + kTail;

  if (shown_ < n && t_ >= shown_ * kCelebrationLetterGap) {
    Vector2 at = letterPos(shown_);
    char c = name_[shown_];
    Color col = colorForChar(c);
    // Letters stay up until the whole show is over, so the name reads as a word.
    bt.show(std::string(1, c), at, col, 250.0f, lifeLeft - t_ + 0.3f);
    if (theme_ == NameTheme::Hearts) burstHearts(ps, at, 6);
    else burstStars(ps, at, 8);
    burstSparkles(ps, at, col, 10);
    // Rising pentatonic run, one note per letter.
    audio::playNote(2 + shown_, 0.9f);
    audio::play(Sfx::Pop, 0.5f, 1.1f + shown_ * 0.06f);
    ++shown_;
    return Event::Letter;
  }

  if (!finaleDone_ && t_ >= finaleAt) {
    finaleDone_ = true;
    audio::play(Sfx::Cheer, 1.0f);
    audio::play(Sfx::Sparkle, 0.9f);
    audio::playNote(2 + n, 1.0f);
    audio::playNote(4 + n, 1.0f);
    audio::playNote(6 + n, 1.0f);
    burstConfetti(ps, {120.0f, 60.0f}, 45);
    burstConfetti(ps, {CANVAS_W - 120.0f, 60.0f}, 45);
    burstConfetti(ps, {CANVAS_W * 0.5f, 40.0f}, 40);
    for (int i = 0; i < n; ++i) {
      Vector2 at = letterPos(i);
      if (theme_ == NameTheme::Hearts) burstHearts(ps, at, 8);
      else burstStars(ps, at, 10);
    }
    return Event::Finale;
  }

  if (t_ >= lifeLeft) {
    t_ = -1.0f;
    return Event::Done;
  }
  return Event::None;
}
