#pragma once

#include "big_text.hpp"
#include "particles.hpp"
#include "scene.hpp"

#include <string>

// The shared part of the "you typed your name" easter egg: the name is spelled
// out letter by letter across the top of the screen with a rising xylophone
// run, then a big finale. Scenes layer their own extras on top of the events
// this reports.
class Celebration {
 public:
  enum class Event { None, Letter, Finale, Done };

  void start(const std::string& name, NameTheme theme);
  // Advances the timeline and fires at most one event per frame.
  Event update(float dt, ParticleSystem& ps, BigText& bt);

  bool active() const { return t_ >= 0.0f; }
  NameTheme theme() const { return theme_; }
  const std::string& name() const { return name_; }
  // Where the letter at `index` sits, so scenes can aim effects at it.
  Vector2 letterPos(int index) const;
  int letterCount() const { return static_cast<int>(name_.size()); }
  // Letters revealed so far; right after Event::Letter this is the index of
  // the newest letter plus one.
  int lettersShown() const { return shown_; }

 private:
  std::string name_;
  NameTheme theme_ = NameTheme::Stars;
  float t_ = -1.0f;
  int shown_ = 0;
  bool finaleDone_ = false;
};

// Letters appear this far apart in time.
constexpr float kCelebrationLetterGap = 0.26f;
constexpr float kCelebrationLetterY = 300.0f;
