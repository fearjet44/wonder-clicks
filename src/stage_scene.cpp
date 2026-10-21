#include "stage_scene.hpp"

#include "audio.hpp"
#include "font.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float kStageY = 790.0f;   // where the dancers' shoes are
constexpr float kStageLeft = 120.0f;
constexpr float kStageRight = 1800.0f;
constexpr float kLeadMin = 230.0f;
constexpr float kLeadMax = 1690.0f;
constexpr float kLeadSpeed = 460.0f;
// Which princess is the lead singer survives trips back to the menu.
int g_rememberedLead = 1;
}  // namespace

void StageScene::enter() {
  lead_ = g_rememberedLead;
  dancers_.clear();
  const float xs[] = {480.0f, 800.0f, 1120.0f, 1440.0f};
  for (int i = 0; i < 4; ++i) {
    Princess p;
    p.style = princessStyle(i);
    p.pos = {xs[i], kStageY};
    p.scale = (i == lead_) ? 1.08f : 0.96f;
    p.dancePhase = (i % 2) * 0.5f;
    p.lead = (i == lead_);
    p.facing = (i < 2) ? 1.0f : -1.0f;
    dancers_.push_back(p);
  }
  crowd_.clear();
  const Color bodies[] = {Color{40, 30, 70, 255}, Color{30, 40, 80, 255}, Color{60, 30, 60, 255}, Color{35, 45, 60, 255}};
  for (int row = 0; row < 2; ++row) {
    int n = row == 0 ? 20 : 23;
    for (int i = 0; i < n; ++i) {
      Fan f;
      f.x = (CANVAS_W / static_cast<float>(n)) * (i + 0.5f) + (row == 1 ? 24.0f : 0.0f) + frand(-14, 14);
      f.y = row == 0 ? 930.0f : 1030.0f;
      f.phase = frand(0.0f, 1.0f);
      f.body = bodies[irand(0, 3)];
      f.stick = randomCandyColor();
      f.armsUp = chance(0.4f);
      crowd_.push_back(f);
    }
  }
  audio::playSong(0);
  songBanner_ = 3.0f;
  lastBeat_ = -1;
}

void StageScene::switchSong(int index) {
  index = ((index % audio::songCount()) + audio::songCount()) % audio::songCount();
  if (index == audio::currentSong()) {
    songBanner_ = 2.0f;
    return;
  }
  audio::playSong(index);
  songBanner_ = 3.0f;
  lightHue_ += 90.0f;
  flash_ = 0.6f;
  burstConfetti(particles_, {CANVAS_W * 0.5f, 120.0f}, 50);
  audio::play(Sfx::Sparkle, 0.8f);
}

void StageScene::setLead(int index) {
  index = ((index % static_cast<int>(dancers_.size())) + static_cast<int>(dancers_.size())) %
          static_cast<int>(dancers_.size());
  if (index == lead_) return;
  Princess& old = dancers_[lead_];
  old.lead = false;
  old.scale = 0.96f;
  old.moving = false;
  old.walkT = 0.0f;
  lead_ = index;
  g_rememberedLead = index;
  Princess& next = dancers_[lead_];
  next.lead = true;
  next.scale = 1.08f;
  princessPose(next);
  bigText_.show(next.style.name, {next.pos.x, next.pos.y - 330.0f}, next.style.gown, 90.0f, 1.8f);
  burstSparkles(particles_, princessHeadPos(next), palette::GOLDEN, 26);
  burstStars(particles_, {next.pos.x, next.pos.y - 140.0f}, 10);
  audio::play(Sfx::Sparkle, 0.9f, 1.1f);
  audio::play(Sfx::Cheer, 0.5f);
  flash_ = 0.25f;
  for (Fan& f : crowd_) f.armsUp = true;
}

void StageScene::onName(const std::string& name, NameTheme theme) {
  hintTimer_ = 0.0f;
  celebration_.start(name, theme);
  lightHue_ += 120.0f;
  flash_ = 0.5f;
  princessPose(dancers_[lead_]);
  for (Fan& f : crowd_) f.armsUp = true;
}

void StageScene::updateCelebration(float dt) {
  Celebration::Event ev = celebration_.update(dt, particles_, bigText_);
  if (ev == Celebration::Event::None || ev == Celebration::Event::Done) return;
  bool hearts = celebration_.theme() == NameTheme::Hearts;

  if (ev == Celebration::Event::Letter) {
    // The dancers take turns reacting to each letter, lights cycle along.
    int i = celebration_.lettersShown() - 1;
    Princess& p = dancers_[static_cast<size_t>(i) % dancers_.size()];
    if (hearts) princessSpin(p);
    else princessJump(p);
    lightHue_ += 30.0f;
    flash_ = std::max(flash_, 0.15f);
    return;
  }

  // Finale: the whole group strikes a pose under a rain of hearts or stars.
  flash_ = 0.7f;
  lightHue_ += 60.0f;
  for (Princess& p : dancers_) {
    princessPose(p);
    if (hearts) burstHearts(particles_, princessHeadPos(p), 14);
    else burstStars(particles_, princessHeadPos(p), 16);
  }
  for (Fan& f : crowd_) f.armsUp = true;
  burstConfetti(particles_, {kStageLeft + 40.0f, kStageY - 40.0f}, 40);
  burstConfetti(particles_, {kStageRight - 40.0f, kStageY - 40.0f}, 40);
  for (int i = 0; i < 10; ++i) {
    Vector2 at{frand(200.0f, CANVAS_W - 200.0f), frand(-40.0f, 40.0f)};
    if (hearts) burstHearts(particles_, at, 4);
    else burstStars(particles_, at, 5);
  }
}

void StageScene::stageEffect(int which, Vector2 at) {
  switch (which % 4) {
    case 0:
      burstHearts(particles_, at, 12);
      break;
    case 1:
      burstStars(particles_, at, 16);
      break;
    case 2:
      burstConfetti(particles_, {at.x, 60.0f}, 40);
      break;
    default:
      lightHue_ += 70.0f;
      flash_ = 0.5f;
      burstSparkles(particles_, at, hsv(lightHue_, 0.6f, 1.0f), 20);
      break;
  }
}

void StageScene::onChar(int cp) {
  if (cp == ' ') return;
  if (cp >= '1' && cp <= '4') {
    switchSong(cp - '1');
    return;
  }
  hintTimer_ = 0.0f;
  Vector2 at{frand(300.0f, CANVAS_W - 300.0f), frand(200.0f, 520.0f)};
  bigText_.showChar(cp, at, colorForChar(cp), 300.0f);
  stageEffect(effectCounter_++, {at.x, at.y + 120.0f});
  audio::playLetter(cp, 0.8f);
  burstNotes(particles_, {at.x, at.y + 80.0f}, colorForChar(cp), 4);
}

void StageScene::onKey(int key) {
  Princess& lead = dancers_[lead_];
  switch (key) {
    case KEY_UP:
    case KEY_W:
      princessJump(lead);
      audio::play(Sfx::Jump, 0.8f);
      hintTimer_ = 0.0f;
      break;
    case KEY_DOWN:
    case KEY_S:
      princessSpin(lead);
      audio::play(Sfx::Spin, 0.8f);
      hintTimer_ = 0.0f;
      break;
    case KEY_SPACE:
    case KEY_ENTER:
    case KEY_KP_ENTER:
      princessPose(lead);
      burstSparkles(particles_, princessHeadPos(lead), palette::GOLDEN, 30);
      burstStars(particles_, {lead.pos.x, lead.pos.y - 120.0f}, 14);
      audio::play(Sfx::Cheer, 0.9f);
      flash_ = 0.4f;
      for (Fan& f : crowd_) f.armsUp = true;
      hintTimer_ = 0.0f;
      break;
    case KEY_LEFT:
    case KEY_RIGHT:
    case KEY_A:
    case KEY_D:
      hintTimer_ = 0.0f;
      break;
    case KEY_TAB:
      setLead(lead_ + 1);
      hintTimer_ = 0.0f;
      break;
    default:
      break;
  }
}

void StageScene::onClick(Vector2 pos) {
  hintTimer_ = 0.0f;
  // The lead is drawn on top, so she wins overlapping hits.
  if (CheckCollisionPointRec(pos, princessBounds(dancers_[lead_]))) {
    princessSpin(dancers_[lead_]);
    burstHearts(particles_, princessHeadPos(dancers_[lead_]), 10);
    audio::play(Sfx::Spin, 0.8f, 1.0f);
    audio::play(Sfx::Cheer, 0.5f);
    return;
  }
  for (size_t i = 0; i < dancers_.size(); ++i) {
    if (CheckCollisionPointRec(pos, princessBounds(dancers_[i]))) {
      // Clicking a backup dancer hands her the microphone.
      princessSpin(dancers_[i]);
      burstHearts(particles_, princessHeadPos(dancers_[i]), 10);
      audio::play(Sfx::Spin, 0.8f, 1.15f);
      setLead(static_cast<int>(i));
      return;
    }
  }
  burstSparkles(particles_, pos, hsv(lightHue_ + 40.0f, 0.5f, 1.0f), 22);
  burstNotes(particles_, pos, palette::SNOW, 3);
  audio::play(Sfx::Sparkle, 0.7f, frand(0.9f, 1.2f));
  if (pos.y < 450.0f) {
    lightHue_ += 25.0f;
    flash_ = 0.2f;
  }
}

void StageScene::choreography(int beatIndex) {
  // Backup dancers do synchronized moves at phrase boundaries.
  if (beatIndex % 8 == 6) {
    for (size_t i = 0; i < dancers_.size(); ++i)
      if (static_cast<int>(i) != lead_) princessJump(dancers_[i]);
  }
  if (beatIndex % 16 == 14) {
    for (size_t i = 0; i < dancers_.size(); ++i)
      if (static_cast<int>(i) != lead_) princessSpin(dancers_[i]);
  }
  if (beatIndex % 32 == 0 && beatIndex > 0) {
    burstConfetti(particles_, {kStageLeft + 40.0f, kStageY - 40.0f}, 35);
    burstConfetti(particles_, {kStageRight - 40.0f, kStageY - 40.0f}, 35);
    for (size_t i = 0; i < dancers_.size(); ++i)
      if (static_cast<int>(i) != lead_) princessPose(dancers_[i]);
  }
  if (beatIndex % 4 == 0) {
    for (Fan& f : crowd_)
      if (chance(0.3f)) f.armsUp = !f.armsUp;
  }
}

void StageScene::update(const FrameInput& in) {
  time_ += in.dt;
  hintTimer_ -= in.dt;
  songBanner_ -= in.dt;
  flash_ = std::max(0.0f, flash_ - in.dt);

  Princess& lead = dancers_[lead_];
  float move = 0.0f;
  if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) move += 1.0f;
  if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) move -= 1.0f;
  if (move != 0.0f) {
    lead.pos.x = clampf(lead.pos.x + move * kLeadSpeed * in.dt, kLeadMin, kLeadMax);
    lead.facing = move > 0 ? 1.0f : -1.0f;
    lead.moving = true;
    if (chance(in.dt * 10.0f)) burstSparkles(particles_, {lead.pos.x, lead.pos.y}, palette::SNOW, 2);
  } else {
    lead.moving = false;
    lead.walkT = 0.0f;
  }

  for (Princess& p : dancers_) {
    updatePrincess(p, in.dt);
    if (p.spinT >= 0.0f && chance(in.dt * 30.0f))
      burstSparkles(particles_, {p.pos.x + frand(-50, 50), p.pos.y - frand(20, 220)}, palette::LEMON, 1);
    if (p.poseT >= 0.0f && chance(in.dt * 20.0f)) burstStars(particles_, princessHeadPos(p), 1);
  }

  int b = audio::beatIndex();
  if (b != lastBeat_) {
    lastBeat_ = b;
    choreography(b);
  }

  // Attract mode: the lead keeps performing while nobody is at the keyboard.
  if (in.idle > 10.0f) {
    idleMove_ -= in.dt;
    if (idleMove_ <= 0.0f) {
      idleMove_ = frand(2.0f, 4.0f);
      int pick = irand(0, 2);
      if (pick == 0) princessJump(lead);
      else if (pick == 1) princessSpin(lead);
      else stageEffect(irand(0, 3), {frand(400.0f, 1500.0f), frand(200.0f, 500.0f)});
    }
  }

  updateCelebration(in.dt);
  particles_.update(in.dt);
  bigText_.update(in.dt);
}

void StageScene::drawLedWall(float beat) const {
  const int cols = 26, rows = 6;
  const float cell = 58.0f, gap = 6.0f;
  const float x0 = (CANVAS_W - cols * (cell + gap)) * 0.5f, y0 = 70.0f;
  int bi = static_cast<int>(std::floor(beat));
  float phase = beat - std::floor(beat);
  int pattern = (bi / 16) % 4;
  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      float v;
      switch (pattern) {
        case 0: v = 0.5f + 0.5f * std::sin((c + r) * 0.5f + beat * 2.0f); break;
        case 1: v = ((c / 2 + bi) % 2 == r % 2) ? 1.0f : 0.25f; break;
        case 2: {
          float dx = c - cols * 0.5f + 0.5f, dy = (r - rows * 0.5f + 0.5f) * 2.0f;
          v = 0.5f + 0.5f * std::cos(std::sqrt(dx * dx + dy * dy) * 0.7f - beat * 3.0f);
          break;
        }
        default: v = (std::fmod(c + beat * 4.0f, 6.0f) < 2.0f) ? 1.0f : 0.3f; break;
      }
      float hue = lightHue_ + c * 6.0f + r * 12.0f + beat * 10.0f;
      Color col = hsv(hue, 0.7f, 0.35f + 0.65f * v * (1.0f - 0.3f * phase));
      DrawRectangleRounded({x0 + c * (cell + gap), y0 + r * (cell + gap), cell, cell}, 0.25f, 4, col);
    }
  }
  DrawRectangleLinesEx({x0 - 12, y0 - 12, cols * (cell + gap) + 18, rows * (cell + gap) + 18}, 6, withAlpha(BLACK, 0.5f));
}

void StageScene::drawSpotlights(float beat) const {
  for (int i = 0; i < 3; ++i) {
    float sx = 480.0f + i * 480.0f;
    float angle = std::sin(time_ * 0.8f + i * 2.1f) * 28.0f + (i - 1) * 8.0f;
    float a = (90.0f + angle) * DEG2RAD;
    float len = 1000.0f;
    Vector2 top{sx, 0.0f};
    Vector2 end{sx + std::cos(a) * len, std::sin(a) * len};
    Vector2 perp{-std::sin(a) * 90.0f, std::cos(a) * 90.0f};
    Color col = withAlpha(hsv(lightHue_ + i * 60.0f, 0.5f, 1.0f), 0.16f + 0.08f * std::sin(beat * PI_F));
    DrawTriangle(top, {end.x + perp.x, end.y + perp.y}, {end.x - perp.x, end.y - perp.y}, col);
    DrawCircleV(top, 26.0f, Color{30, 30, 40, 255});
    DrawCircleV({top.x, top.y + 6.0f}, 14.0f, brighten(col, 0.5f));
  }
  // Lasers that flick with the beat.
  for (int i = 0; i < 6; ++i) {
    float x = 200.0f + i * 300.0f;
    float sway = std::sin(beat * PI_F + i) * 220.0f;
    DrawLineEx({x, 0.0f}, {x + sway, kStageY - 30.0f}, 3.0f, withAlpha(hsv(lightHue_ + i * 40.0f, 0.8f, 1.0f), 0.35f));
  }
}

void StageScene::drawStage(float beat) const {
  float w = kStageRight - kStageLeft;
  DrawRectangleRounded({kStageLeft, kStageY - 26.0f, w, 90.0f}, 0.2f, 8, Color{90, 40, 110, 255});
  DrawRectangleRounded({kStageLeft, kStageY - 30.0f, w, 40.0f}, 0.3f, 8, Color{150, 80, 190, 255});
  DrawRectangle(static_cast<int>(kStageLeft), static_cast<int>(kStageY + 20.0f), static_cast<int>(w), 48,
                Color{70, 30, 90, 255});
  int phase = static_cast<int>(std::floor(beat)) % 2;
  for (int i = 0; i < 28; ++i) {
    float x = kStageLeft + 40.0f + i * (w - 80.0f) / 27.0f;
    bool on = (i % 2) == phase;
    Color c = on ? hsv(lightHue_ + i * 12.0f, 0.5f, 1.0f) : Color{50, 30, 70, 255};
    DrawCircleV({x, kStageY + 44.0f}, 10.0f, c);
    if (on) drawSoftGlow({x, kStageY + 44.0f}, 24.0f, withAlpha(c, 0.6f));
  }
  // Floor glow under the dancers.
  for (const Princess& p : dancers_)
    DrawEllipse(static_cast<int>(p.pos.x), static_cast<int>(kStageY - 8.0f), 90.0f, 16.0f,
                withAlpha(hsv(lightHue_, 0.4f, 1.0f), 0.25f));
}

void StageScene::drawCrowd(float beat) const {
  for (const Fan& f : crowd_) {
    float bob = std::fabs(std::sin((beat + f.phase) * PI_F)) * 14.0f;
    float y = f.y - bob;
    Color body = f.body;
    DrawRectangleRounded({f.x - 34.0f, y - 40.0f, 68.0f, 120.0f}, 0.5f, 6, body);
    DrawCircleV({f.x, y - 58.0f}, 24.0f, body);
    if (f.armsUp) {
      float wave = std::sin((beat + f.phase) * PI_F * 2.0f) * 14.0f;
      DrawLineEx({f.x - 28.0f, y - 30.0f}, {f.x - 48.0f + wave, y - 110.0f}, 10.0f, body);
      DrawLineEx({f.x + 28.0f, y - 30.0f}, {f.x + 48.0f + wave, y - 110.0f}, 10.0f, body);
      DrawLineEx({f.x - 48.0f + wave, y - 110.0f}, {f.x - 52.0f + wave, y - 150.0f}, 7.0f, f.stick);
      DrawLineEx({f.x + 48.0f + wave, y - 110.0f}, {f.x + 52.0f + wave, y - 150.0f}, 7.0f, f.stick);
      drawSoftGlow({f.x - 52.0f + wave, y - 150.0f}, 18.0f, withAlpha(f.stick, 0.7f));
      drawSoftGlow({f.x + 52.0f + wave, y - 150.0f}, 18.0f, withAlpha(f.stick, 0.7f));
    } else {
      DrawLineEx({f.x - 30.0f, y - 30.0f}, {f.x - 40.0f, y + 30.0f}, 10.0f, body);
      DrawLineEx({f.x + 30.0f, y - 30.0f}, {f.x + 40.0f, y + 30.0f}, 10.0f, body);
    }
  }
}

void StageScene::drawHud() const {
  std::string song = std::string("song: ") + audio::songName(std::max(0, audio::currentSong())) + "   (1 2 3 4)";
  Vector2 m = MeasureTextEx(bigFont(), song.c_str(), 28.0f, 1.0f);
  DrawRectangleRounded({24.0f, 20.0f, m.x + 32.0f, 44.0f}, 0.5f, 8, withAlpha(BLACK, 0.45f));
  DrawTextEx(bigFont(), song.c_str(), {40.0f, 29.0f}, 28.0f, 1.0f, WHITE);
  std::string who = std::string("princess: ") + dancers_[lead_].style.name + "   (click one to swap)";
  Vector2 mw = MeasureTextEx(bigFont(), who.c_str(), 28.0f, 1.0f);
  float wx = 24.0f + m.x + 32.0f + 16.0f;
  DrawRectangleRounded({wx, 20.0f, mw.x + 32.0f, 44.0f}, 0.5f, 8, withAlpha(BLACK, 0.45f));
  DrawCircleV({wx + 20.0f, 42.0f}, 9.0f, dancers_[lead_].style.gown);
  DrawTextEx(bigFont(), who.c_str(), {wx + 16.0f, 29.0f}, 28.0f, 1.0f, WHITE);
  if (songBanner_ > 0.0f) {
    float a = clampf(songBanner_, 0.0f, 1.0f);
    float pop = easeOutBack(clampf((3.0f - songBanner_) / 0.3f, 0.0f, 1.0f));
    drawFlatText(audio::songName(std::max(0, audio::currentSong())), {CANVAS_W * 0.5f, 560.0f}, 110.0f * pop,
                 withAlpha(palette::LEMON, a), withAlpha(BLACK, 0.5f * a));
  }
  if (hintTimer_ > 0.0f) {
    float a = clampf(hintTimer_, 0.0f, 1.0f);
    drawFlatText("arrows move the princess, up jumps, down spins, space poses, click a princess to pick her",
                 {CANVAS_W * 0.5f, 620.0f}, 32.0f, withAlpha(WHITE, a), withAlpha(BLACK, 0.5f * a));
  }
}

void StageScene::draw(const FrameInput& in) {
  (void)in;
  float beat = audio::beat();
  Color top = mix(palette::NIGHT, hsv(lightHue_, 0.7f, 0.35f), 0.4f);
  DrawRectangleGradientV(0, 0, CANVAS_W, CANVAS_H, top, palette::NIGHT);
  drawLedWall(beat);
  drawSpotlights(beat);
  drawStage(beat);

  // Backups first, lead on top.
  for (size_t i = 0; i < dancers_.size(); ++i)
    if (static_cast<int>(i) != lead_) drawPrincess(dancers_[i], beat);
  drawPrincess(dancers_[lead_], beat);

  drawCrowd(beat);
  particles_.draw();
  if (flash_ > 0.0f) DrawRectangle(0, 0, CANVAS_W, CANVAS_H, withAlpha(WHITE, flash_ * 0.5f));
  bigText_.draw();
  drawHud();
}
