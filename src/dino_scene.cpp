#include "dino_scene.hpp"

#include "audio.hpp"
#include "font.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float kHorizonY = 485.0f;
constexpr float kMeadowY = 795.0f;
constexpr float kPadTopY = 858.0f;
constexpr float kPadHeight = 186.0f;
constexpr float kPadWidth = 198.0f;
constexpr float kPadGap = 24.0f;
constexpr float kVolcanoX = 330.0f;
constexpr float kVolcanoBaseY = 530.0f;
}  // namespace

void DinoScene::enter() {
  audio::stopSong();
  clouds_.clear();
  queue_.clear();
  particles_.clear();
  bigText_.clear();
  padGlow_.fill(0.0f);

  for (int i = 0; i < 5; ++i) {
    clouds_.push_back({{frand(0.0f, CANVAS_W), frand(65.0f, 250.0f)}, frand(44.0f, 76.0f), frand(8.0f, 18.0f)});
  }

  for (int i = 0; i < kDinoScaleNotes; ++i) {
    Rectangle r = padRect(i);
    Dinosaur d;
    d.style = dinoStyle(i);
    // Gentle amphitheater curve so the band feels framed together.
    float norm = (static_cast<float>(i) - 3.5f) / 3.5f;
    float curveY = kMeadowY - (1.0f - norm * norm) * 24.0f;
    d.pos = {r.x + r.width * 0.5f, curveY};
    d.facing = (i < 4) ? 1.0f : -1.0f;
    d.scale = 0.85f;
    d.idlePhase = i * 0.25f;
    d.highlighted = (i == 0);
    dinos_[i] = d;
  }

  scaleMode_ = DinoScaleMode::Major;
  octaveOffset_ = 0;
  cursorIndex_ = 0;
  lastDragIndex_ = -1;
  demoIndex_ = 0;
  volcanoGlow_ = 0.0f;
  shake_ = 0.0f;
  smokeTimer_ = 0.0f;
  idleTimer_ = 2.0f;
  bannerTimer_ = 2.6f;
  bannerText_ = "DINO MUSIC!";
  hintTimer_ = 7.0f;
}

Rectangle DinoScene::padRect(int index) const {
  float totalW = kDinoScaleNotes * kPadWidth + (kDinoScaleNotes - 1) * kPadGap;
  float x0 = (CANVAS_W - totalW) * 0.5f;
  return {x0 + index * (kPadWidth + kPadGap), kPadTopY, kPadWidth, kPadHeight};
}

Rectangle DinoScene::volcanoHitbox() const {
  return {kVolcanoX - 180.0f, kVolcanoBaseY - 260.0f, 360.0f, 270.0f};
}

Rectangle DinoScene::scalePillRect() const { return {24.0f, 20.0f, 345.0f, 44.0f}; }

Rectangle DinoScene::octavePillRect() const { return {385.0f, 20.0f, 320.0f, 44.0f}; }

Rectangle DinoScene::beatPillRect() const { return {721.0f, 20.0f, 395.0f, 44.0f}; }

Rectangle DinoScene::tunePillRect() const { return {1132.0f, 20.0f, 240.0f, 44.0f}; }

void DinoScene::triggerDino(int index, int codepoint, float volume, bool showNoteText) {
  index = ((index % kDinoScaleNotes) + kDinoScaleNotes) % kDinoScaleNotes;
  for (int i = 0; i < kDinoScaleNotes; ++i) dinos_[i].highlighted = (i == index);
  cursorIndex_ = index;

  Dinosaur& d = dinos_[index];
  dinoTriggerRoar(d);
  padGlow_[index] = 1.0f;

  float pitchMult = dinoScalePitchMult(scaleMode_, index);
  audio::playDinoRoar(index, volume, pitchMult, octaveOffset_);

  Vector2 mouth = dinoMouthPos(d);
  burstNotes(particles_, mouth, d.style.keyColor, 6);
  burstSparkles(particles_, mouth, brighten(d.style.keyColor, 0.25f), 10);

  if (showNoteText) {
    Vector2 textAt{clampf(d.pos.x, 220.0f, CANVAS_W - 220.0f), 255.0f};
    if (codepoint > 32) {
      bigText_.showChar(codepoint, textAt, d.style.keyColor, 260.0f);
      std::string sub = std::string(dinoNoteLabel(scaleMode_, index)) + " - " + dinoSolfegeLabel(scaleMode_, index);
      bigText_.show(sub, {textAt.x, textAt.y + 150.0f}, WHITE, 58.0f, 1.25f);
    } else {
      bigText_.show(dinoSolfegeLabel(scaleMode_, index), textAt, d.style.keyColor, 160.0f, 1.15f);
    }
  }
}

void DinoScene::queueNote(int dinoIndex, float delay, float volume, bool jump) {
  queue_.push_back({dinoIndex, delay, volume, jump});
}

void DinoScene::triggerChorus() {
  hintTimer_ = 0.0f;
  const int chord[4] = {0, 2, 4, 7};
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    dinoTriggerRoar(dinos_[i]);
    dinoTriggerJump(dinos_[i]);
    padGlow_[i] = 1.0f;
    burstNotes(particles_, dinoMouthPos(dinos_[i]), dinos_[i].style.keyColor, 4);
  }
  for (int idx : chord) {
    audio::playDinoRoar(idx, 0.72f, dinoScalePitchMult(scaleMode_, idx), octaveOffset_);
  }
  triggerVolcano(false);
  shake_ = 0.28f;
  bigText_.show("ROAAAR!", {CANVAS_W * 0.5f, 280.0f}, palette::LEMON, 190.0f, 1.5f);
}

void DinoScene::triggerStomp() {
  hintTimer_ = 0.0f;
  audio::play(Sfx::Stomp, 0.95f, frand(0.92f, 1.08f));
  audio::playDinoRoar(0, 0.80f, dinoScalePitchMult(scaleMode_, 0), std::max(kDinoOctaveMin, octaveOffset_ - 1));
  shake_ = 0.42f;
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    dinoTriggerStomp(dinos_[i]);
    padGlow_[i] = std::max(padGlow_[i], 0.55f);
    burstSparkles(particles_, {dinos_[i].pos.x, dinos_[i].pos.y}, dinos_[i].style.accent, 6);
  }
  bigText_.show("STOMP!", {CANVAS_W * 0.5f, 300.0f}, palette::CORAL, 165.0f, 1.2f);
}

void DinoScene::triggerVolcano(bool toggleBeat) {
  volcanoGlow_ = 1.0f;
  Vector2 crater{kVolcanoX, kVolcanoBaseY - 210.0f};
  burstStars(particles_, crater, 22);
  burstConfetti(particles_, crater, 42);
  burstNotes(particles_, crater, palette::LEMON, 8);
  audio::play(Sfx::Volcano, 0.85f, frand(0.95f, 1.05f));
  if (toggleBeat) toggleGroove();
}

void DinoScene::cycleScale() {
  hintTimer_ = 0.0f;
  int next = (static_cast<int>(scaleMode_) + 1) % static_cast<int>(DinoScaleMode::Count);
  scaleMode_ = static_cast<DinoScaleMode>(next);
  bannerText_ = dinoScaleModeName(scaleMode_);
  bannerTimer_ = 2.4f;
  audio::play(Sfx::Sparkle, 0.8f);
  // Quick cheerful 4-note preview of the new scale.
  queue_.clear();
  queueNote(0, 0.00f, 0.78f, false);
  queueNote(2, 0.12f, 0.78f, false);
  queueNote(4, 0.24f, 0.78f, false);
  queueNote(7, 0.36f, 0.85f, true);
}

void DinoScene::changeOctave(int delta) {
  hintTimer_ = 0.0f;
  int next = clampDinoOctave(octaveOffset_ + delta);
  bool changed = (next != octaveOffset_);
  octaveOffset_ = next;
  bannerText_ = std::string("OCTAVE: ") + dinoOctaveName(octaveOffset_);
  bannerTimer_ = 2.0f;
  if (delta < 0) {
    shake_ = std::max(shake_, changed ? 0.24f : 0.10f);
    for (Dinosaur& d : dinos_) dinoTriggerStomp(d);
    if (changed) audio::play(Sfx::Stomp, 0.45f, 0.95f);
  } else if (delta > 0) {
    for (Dinosaur& d : dinos_) dinoTriggerJump(d);
  }
  // Immediately preview the active dinosaur's roar at the new octave.
  queue_.clear();
  triggerDino(cursorIndex_, 0, 0.92f, false);
}

void DinoScene::toggleGroove() {
  hintTimer_ = 0.0f;
  if (audio::dinoGroovePlaying()) {
    audio::stopDinoGroove();
    bannerText_ = "FREE PLAY";
  } else {
    audio::startDinoGroove();
    bannerText_ = "JUNGLE BEAT!";
  }
  bannerTimer_ = 2.2f;
}

void DinoScene::startDemoTune() {
  hintTimer_ = 0.0f;
  queue_.clear();
  struct Step {
    int note;
    float dt;
  };
  static const Step kTwinkle[] = {
      {0, 0.0f}, {0, 0.34f}, {4, 0.68f}, {4, 1.02f}, {5, 1.36f}, {5, 1.70f}, {4, 2.04f},
      {3, 2.64f}, {3, 2.98f}, {2, 3.32f}, {2, 3.66f}, {1, 4.00f}, {1, 4.34f}, {0, 4.68f},
  };
  static const Step kScaleRun[] = {
      {0, 0.0f}, {1, 0.22f}, {2, 0.44f}, {3, 0.66f}, {4, 0.88f}, {5, 1.10f}, {6, 1.32f}, {7, 1.54f},
      {6, 1.88f}, {5, 2.10f}, {4, 2.32f}, {3, 2.54f}, {2, 2.76f}, {1, 2.98f}, {0, 3.20f},
  };
  static const Step kBounce[] = {
      {0, 0.0f}, {2, 0.26f}, {4, 0.52f}, {7, 0.78f}, {5, 1.14f}, {4, 1.40f},
      {2, 1.66f}, {3, 1.92f}, {4, 2.18f}, {2, 2.44f}, {1, 2.70f}, {0, 2.96f},
  };
  int pick = demoIndex_++ % 3;
  if (pick == 0) {
    bannerText_ = "TWINKLE ROAR!";
    for (const Step& s : kTwinkle) queueNote(s.note, s.dt, 0.84f, s.note == 4 || s.note == 0);
  } else if (pick == 1) {
    bannerText_ = "DINO SCALE!";
    for (const Step& s : kScaleRun) queueNote(s.note, s.dt, 0.82f, s.note == 7 || s.note == 0);
  } else {
    bannerText_ = "DINO BOUNCE!";
    for (const Step& s : kBounce) queueNote(s.note, s.dt, 0.84f, s.note == 7);
  }
  bannerTimer_ = 2.0f;
}

int DinoScene::hitTestPadOrDino(Vector2 pos) const {
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    if (CheckCollisionPointRec(pos, padRect(i))) return i;
  }
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    if (CheckCollisionPointRec(pos, dinoBounds(dinos_[i]))) return i;
  }
  return -1;
}

void DinoScene::onChar(int cp) {
  if (cp == ' ') return;
  if (cp == '9') {
    cycleScale();
    return;
  }
  if (cp == '0') {
    startDemoTune();
    return;
  }
  if (cp == '-' || cp == '_' || cp == '[') {
    changeOctave(-1);
    return;
  }
  if (cp == '=' || cp == '+' || cp == ']') {
    changeOctave(1);
    return;
  }
  DinoKeyHit hit = mapCharToDino(cp);
  if (hit.dinoIndex < 0) return;
  hintTimer_ = 0.0f;
  queue_.clear();  // Kid takes over immediately whenever they hit a key!
  triggerDino(hit.dinoIndex, cp);
}

void DinoScene::onKey(int key) {
  switch (key) {
    case KEY_RIGHT:
      hintTimer_ = 0.0f;
      queue_.clear();
      triggerDino((cursorIndex_ + 1) % kDinoScaleNotes, 0);
      break;
    case KEY_LEFT:
      hintTimer_ = 0.0f;
      queue_.clear();
      triggerDino((cursorIndex_ + kDinoScaleNotes - 1) % kDinoScaleNotes, 0);
      break;
    case KEY_UP:
      hintTimer_ = 0.0f;
      queue_.clear();
      for (Dinosaur& d : dinos_) dinoTriggerJump(d);
      queueNote(0, 0.00f, 0.82f, false);
      queueNote(2, 0.09f, 0.82f, false);
      queueNote(4, 0.18f, 0.82f, false);
      queueNote(7, 0.27f, 0.90f, false);
      break;
    case KEY_DOWN:
      triggerStomp();
      break;
    case KEY_SPACE:
    case KEY_ENTER:
    case KEY_KP_ENTER:
      triggerChorus();
      break;
    case KEY_TAB:
      toggleGroove();
      break;
    case KEY_PAGE_DOWN:
      changeOctave(-1);
      break;
    case KEY_PAGE_UP:
      changeOctave(1);
      break;
    default:
      break;
  }
}

void DinoScene::onClick(Vector2 pos) {
  hintTimer_ = 0.0f;
  if (CheckCollisionPointRec(pos, scalePillRect())) {
    cycleScale();
    return;
  }
  if (CheckCollisionPointRec(pos, octavePillRect())) {
    Rectangle r = octavePillRect();
    changeOctave(pos.x < r.x + r.width * 0.5f ? -1 : 1);
    return;
  }
  if (CheckCollisionPointRec(pos, beatPillRect())) {
    toggleGroove();
    return;
  }
  if (CheckCollisionPointRec(pos, tunePillRect())) {
    startDemoTune();
    return;
  }
  int hit = hitTestPadOrDino(pos);
  if (hit >= 0) {
    queue_.clear();
    lastDragIndex_ = hit;
    triggerDino(hit, 0);
    return;
  }
  if (CheckCollisionPointRec(pos, volcanoHitbox())) {
    triggerVolcano(true);
    return;
  }
  // Clicking the sky or jungle still triggers the dinosaur beneath that column!
  int col = static_cast<int>(clampf(pos.x / CANVAS_W * kDinoScaleNotes, 0.0f, kDinoScaleNotes - 1.0f));
  burstSparkles(particles_, pos, dinos_[col].style.keyColor, 14);
  burstNotes(particles_, pos, dinos_[col].style.keyColor, 4);
  triggerDino(col, 0, 0.85f, false);
}

void DinoScene::onName(const std::string& name, NameTheme theme) {
  hintTimer_ = 0.0f;
  queue_.clear();
  celebration_.start(name, theme);
  triggerVolcano(false);
}

void DinoScene::updateCelebration(float dt) {
  Celebration::Event ev = celebration_.update(dt, particles_, bigText_);
  if (ev == Celebration::Event::None || ev == Celebration::Event::Done) return;
  bool hearts = celebration_.theme() == NameTheme::Hearts;

  if (ev == Celebration::Event::Letter) {
    int idx = (celebration_.lettersShown() - 1) % kDinoScaleNotes;
    dinoTriggerJump(dinos_[idx]);
    triggerDino(idx, 0, 0.72f, false);
    if (hearts) burstHearts(particles_, dinoMouthPos(dinos_[idx]), 6);
    else burstStars(particles_, dinoMouthPos(dinos_[idx]), 8);
    return;
  }

  // Finale: full dino chorus + volcano party!
  triggerChorus();
  for (const Dinosaur& d : dinos_) {
    if (hearts) burstHearts(particles_, dinoMouthPos(d), 8);
    else burstStars(particles_, dinoMouthPos(d), 8);
  }
}

void DinoScene::update(const FrameInput& in) {
  time_ += in.dt;
  hintTimer_ -= in.dt;
  bannerTimer_ = std::max(0.0f, bannerTimer_ - in.dt);
  volcanoGlow_ = std::max(0.0f, volcanoGlow_ - in.dt * 0.7f);
  shake_ = std::max(0.0f, shake_ - in.dt);

  // Mouse-drag glissando across scale keys or dinosaurs!
  if (in.mouseDown) {
    int hit = hitTestPadOrDino(in.mouse);
    if (hit >= 0 && hit != lastDragIndex_) {
      lastDragIndex_ = hit;
      queue_.clear();
      triggerDino(hit, 0, 0.9f, true);
    }
  } else {
    lastDragIndex_ = -1;
  }

  // Drain any queued demo/arpeggio roars.
  for (QueuedRoar& q : queue_) {
    q.delay -= in.dt;
    if (q.delay <= 0.0f) {
      if (q.jump) dinoTriggerJump(dinos_[q.dinoIndex]);
      triggerDino(q.dinoIndex, 0, q.volume, false);
    }
  }
  queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [](const QueuedRoar& q) { return q.delay <= 0.0f; }),
               queue_.end());

  float targetScale = 0.85f * (1.0f - octaveOffset_ * 0.065f);
  for (int i = 0; i < kDinoScaleNotes; ++i) {
    dinos_[i].scale = lerpf(dinos_[i].scale, targetScale, 1.0f - std::pow(0.002f, in.dt));
    updateDinosaur(dinos_[i], in.dt);
    padGlow_[i] = std::max(0.0f, padGlow_[i] - in.dt * 2.2f);
  }

  for (Cloud& c : clouds_) {
    c.pos.x += c.speed * in.dt;
    if (c.pos.x > CANVAS_W + 140.0f) c.pos.x = -140.0f;
  }

  smokeTimer_ -= in.dt;
  if (smokeTimer_ <= 0.0f) {
    smokeTimer_ = volcanoGlow_ > 0.1f ? 0.12f : 0.45f;
    Color col = volcanoGlow_ > 0.1f ? palette::PEACH : withAlpha(WHITE, 0.7f);
    puffSmoke(particles_, {kVolcanoX + frand(-24.0f, 24.0f), kVolcanoBaseY - 216.0f}, col,
              volcanoGlow_ > 0.1f ? 22.0f : 15.0f);
  }

  // Attract mode: play a friendly little riff when nobody touches the keyboard.
  if (in.idle > 9.0f && queue_.empty() && !celebration_.active()) {
    idleTimer_ -= in.dt;
    if (idleTimer_ <= 0.0f) {
      idleTimer_ = frand(4.5f, 7.0f);
      static const int kRiffs[3][4] = {{0, 2, 4, 7}, {7, 4, 2, 0}, {0, 4, 5, 4}};
      int pick = irand(0, 2);
      for (int k = 0; k < 4; ++k) queueNote(kRiffs[pick][k], k * 0.28f, 0.65f, k == 3);
    }
  } else {
    idleTimer_ = 2.0f;
  }

  updateCelebration(in.dt);
  particles_.update(in.dt);
  bigText_.update(in.dt);
}

void DinoScene::drawPalmTree(Vector2 base, float height, float lean, float sway) const {
  Vector2 top{base.x + lean + sway * 10.0f, base.y - height};
  Vector2 mid{base.x + lean * 0.45f + sway * 4.0f, base.y - height * 0.52f};
  DrawLineEx(base, mid, 26.0f, Color{138, 86, 48, 255});
  DrawLineEx(mid, top, 20.0f, Color{158, 102, 58, 255});
  // Trunk rings.
  for (int i = 1; i < 6; ++i) {
    float t = i / 6.0f;
    Vector2 p{lerpf(base.x, top.x, t), lerpf(base.y, top.y, t)};
    DrawCircleV(p, 11.0f - t * 3.0f, Color{118, 72, 38, 255});
  }
  // Coconuts.
  DrawCircleV({top.x - 10.0f, top.y + 10.0f}, 9.0f, Color{102, 62, 34, 255});
  DrawCircleV({top.x + 10.0f, top.y + 12.0f}, 9.0f, Color{102, 62, 34, 255});
  // Lush curved palm fronds.
  const float angles[] = {-155.0f, -120.0f, -60.0f, -25.0f, 15.0f, 165.0f};
  for (int i = 0; i < 6; ++i) {
    float a = (angles[i] + sway * 6.0f) * DEG2RAD;
    float len = (i == 1 || i == 2) ? 88.0f : 104.0f;
    Vector2 tip{top.x + std::cos(a) * len, top.y + std::sin(a) * len + 18.0f};
    Vector2 perp{-std::sin(a) * 18.0f, std::cos(a) * 18.0f};
    Vector2 midF{(top.x + tip.x) * 0.5f, (top.y + tip.y) * 0.5f - 14.0f};
    Color leaf = (i % 2 == 0) ? Color{56, 174, 78, 255} : Color{80, 198, 96, 255};
    DrawTriangle(top, {midF.x + perp.x, midF.y + perp.y}, tip, leaf);
    DrawTriangle(top, tip, {midF.x - perp.x, midF.y - perp.y}, darken(leaf, 0.12f));
  }
}

void DinoScene::drawVolcano(float beat) const {
  float pulse = volcanoGlow_ + (audio::dinoGroovePlaying() ? 0.25f * std::fabs(std::sin(beat * PI_F)) : 0.0f);
  Vector2 peakL{kVolcanoX - 58.0f, kVolcanoBaseY - 210.0f};
  Vector2 peakR{kVolcanoX + 58.0f, kVolcanoBaseY - 210.0f};
  Vector2 baseL{kVolcanoX - 205.0f, kVolcanoBaseY + 12.0f};
  Vector2 baseR{kVolcanoX + 205.0f, kVolcanoBaseY + 12.0f};

  // Warm crater glow behind peak.
  drawSoftGlow({kVolcanoX, kVolcanoBaseY - 208.0f}, 95.0f + pulse * 60.0f,
               withAlpha(Color{255, 160, 60, 255}, 0.28f + pulse * 0.45f));

  // Mountain cone.
  Color rock = Color{118, 92, 102, 255};
  Color rockShade = Color{92, 70, 82, 255};
  DrawTriangle(peakL, baseL, baseR, rock);
  DrawTriangle(peakL, baseR, peakR, rock);
  DrawTriangle(peakR, {kVolcanoX + 18.0f, kVolcanoBaseY + 12.0f}, baseR, rockShade);

  // Cute dripping lava crown at the rim.
  Color lava = mix(Color{255, 120, 50, 255}, palette::LEMON, clampf(pulse, 0.0f, 1.0f));
  DrawEllipse(static_cast<int>(kVolcanoX), static_cast<int>(kVolcanoBaseY - 208.0f), 58.0f, 15.0f, lava);
  DrawCircleV({kVolcanoX - 26.0f, kVolcanoBaseY - 190.0f}, 11.0f, lava);
  DrawCircleV({kVolcanoX + 14.0f, kVolcanoBaseY - 182.0f}, 13.0f, lava);
  DrawCircleV({kVolcanoX + 38.0f, kVolcanoBaseY - 194.0f}, 9.0f, lava);
  DrawEllipse(static_cast<int>(kVolcanoX), static_cast<int>(kVolcanoBaseY - 210.0f), 42.0f, 9.0f, palette::LEMON);
}

void DinoScene::drawBackground(float beat) const {
  // Warm tropical prehistoric sky.
  DrawRectangleGradientV(0, 0, CANVAS_W, static_cast<int>(kHorizonY + 40.0f), Color{74, 196, 248, 255},
                         Color{255, 228, 174, 255});

  // Smiling sun in upper right.
  Vector2 sun{1680.0f, 132.0f};
  drawSoftGlow(sun, 165.0f, withAlpha(palette::SUN, 0.45f));
  for (int i = 0; i < 12; ++i) {
    float a = time_ * 0.25f + i * PI_F / 6.0f;
    DrawLineEx({sun.x + std::cos(a) * 78.0f, sun.y + std::sin(a) * 78.0f},
               {sun.x + std::cos(a) * 120.0f, sun.y + std::sin(a) * 120.0f}, 9.0f, withAlpha(palette::SUN, 0.55f));
  }
  DrawCircleV(sun, 64.0f, palette::SUN);
  drawEye({sun.x - 19.0f, sun.y - 9.0f}, 8.5f, palette::INK);
  drawEye({sun.x + 19.0f, sun.y - 9.0f}, 8.5f, palette::INK);
  drawSmile({sun.x, sun.y + 8.0f}, 20.0f, 4.5f, palette::INK);

  // Drifting clouds.
  for (const Cloud& c : clouds_) drawCloud(c.pos, c.size, palette::CLOUD);

  // Friendly volcano peeking over the far hills.
  drawVolcano(beat);

  // Far prehistoric mountain hills.
  for (int i = 0; i < 6; ++i) {
    float x = i * 420.0f - 80.0f;
    DrawEllipse(static_cast<int>(x), static_cast<int>(kHorizonY + 55.0f), 340.0f, 130.0f, Color{134, 206, 124, 255});
  }
  // Mid jungle hills.
  for (int i = 0; i < 5; ++i) {
    float x = i * 470.0f + 130.0f;
    DrawEllipse(static_cast<int>(x), static_cast<int>(kHorizonY + 95.0f), 320.0f, 125.0f, Color{98, 190, 92, 255});
  }

  // Swaying palm trees framing the valley.
  float sway = std::sin(time_ * 1.4f + (audio::dinoGroovePlaying() ? beat * 0.5f : 0.0f));
  drawPalmTree({95.0f, 595.0f}, 215.0f, 28.0f, sway);
  drawPalmTree({635.0f, 555.0f}, 165.0f, -20.0f, -sway * 0.8f);
  drawPalmTree({1380.0f, 560.0f}, 178.0f, 22.0f, sway * 0.9f);
  drawPalmTree({1825.0f, 600.0f}, 220.0f, -30.0f, -sway);

  // Main sunny dino meadow.
  DrawRectangleGradientV(0, static_cast<int>(kHorizonY + 65.0f), CANVAS_W,
                         CANVAS_H - static_cast<int>(kHorizonY + 65.0f), Color{102, 198, 86, 255},
                         Color{62, 146, 62, 255});

  // Subtle prehistoric stone/grass musical stage ellipse.
  DrawEllipse(CANVAS_W / 2, static_cast<int>(kMeadowY - 12.0f), 910.0f, 92.0f, Color{128, 214, 102, 255});
  DrawEllipse(CANVAS_W / 2, static_cast<int>(kMeadowY - 8.0f), 870.0f, 76.0f, Color{142, 222, 114, 255});

  // Little bouncing jungle ferns along the horizon edge.
  for (int i = 0; i < 14; ++i) {
    float fx = 60.0f + i * 140.0f;
    float fy = 610.0f + (i % 3) * 16.0f;
    float wiggle = std::sin(time_ * 2.5f + i) * 5.0f;
    Color fcol = (i % 2 == 0) ? Color{52, 152, 66, 255} : Color{64, 170, 74, 255};
    DrawEllipse(static_cast<int>(fx - 14.0f + wiggle), static_cast<int>(fy - 10.0f), 22.0f, 10.0f, fcol);
    DrawEllipse(static_cast<int>(fx + 14.0f + wiggle), static_cast<int>(fy - 10.0f), 22.0f, 10.0f, fcol);
    DrawEllipse(static_cast<int>(fx + wiggle * 0.5f), static_cast<int>(fy - 20.0f), 14.0f, 18.0f, brighten(fcol, 0.1f));
  }
}

void DinoScene::drawScalePads() const {
  // Warm wooden xylophone rail behind the 8 giant rainbow scale keys.
  Rectangle first = padRect(0);
  Rectangle last = padRect(kDinoScaleNotes - 1);
  float railX = first.x - 24.0f;
  float railW = (last.x + last.width) - first.x + 48.0f;
  DrawRectangleRounded({railX, kPadTopY + 18.0f, railW, kPadHeight - 10.0f}, 0.25f, 8, Color{92, 58, 34, 255});
  DrawRectangleRounded({railX + 8.0f, kPadTopY + 26.0f, railW - 16.0f, kPadHeight - 26.0f}, 0.22f, 8,
                       Color{124, 80, 48, 255});

  for (int i = 0; i < kDinoScaleNotes; ++i) {
    Rectangle r = padRect(i);
    float glow = padGlow_[i];
    float pressY = glow * 10.0f;
    Color base = dinos_[i].style.keyColor;
    Color face = glow > 0.05f ? brighten(base, glow * 0.35f) : base;
    Color edge = darken(base, 0.28f);

    Rectangle pushed{r.x, r.y + pressY, r.width, r.height - pressY * 0.4f};
    if (glow > 0.05f) {
      DrawRectangleRounded({pushed.x - 8.0f, pushed.y - 8.0f, pushed.width + 16.0f, pushed.height + 16.0f}, 0.24f, 10,
                           withAlpha(brighten(base, 0.5f), glow * 0.65f));
    }
    // 3D chunky key depth edge.
    DrawRectangleRounded({pushed.x, pushed.y + 12.0f, pushed.width, pushed.height}, 0.22f, 10, edge);
    // Main glossy key cap.
    DrawRectangleRounded(pushed, 0.22f, 10, face);
    // Top glossy sheen + xylophone peg dots.
    DrawRectangleRounded({pushed.x + 12.0f, pushed.y + 10.0f, pushed.width - 24.0f, 34.0f}, 0.5f, 8,
                         withAlpha(WHITE, 0.24f));
    DrawCircleV({pushed.x + pushed.width * 0.5f, pushed.y + 22.0f}, 6.5f, withAlpha(WHITE, 0.72f));

    // Note letter ("C"), solfege ("DO"), and keyboard shortcut badge ("A / 1").
    float cx = pushed.x + pushed.width * 0.5f;
    drawFlatText(dinoNoteLabel(scaleMode_, i), {cx, pushed.y + 72.0f}, 66.0f, WHITE, withAlpha(BLACK, 0.35f));
    drawFlatText(dinoSolfegeLabel(scaleMode_, i), {cx, pushed.y + 118.0f}, 28.0f, withAlpha(WHITE, 0.92f),
                 withAlpha(BLACK, 0.28f));

    std::string keyHint = std::string(dinoKeyLabel(i)) + "  /  " + dinoNumLabel(i);
    DrawRectangleRounded({cx - 56.0f, pushed.y + pushed.height - 44.0f, 112.0f, 32.0f}, 0.5f, 6,
                         withAlpha(BLACK, 0.28f));
    drawFlatText(keyHint.c_str(), {cx, pushed.y + pushed.height - 28.0f}, 24.0f, palette::LEMON,
                 withAlpha(BLACK, 0.25f));
  }
}

void DinoScene::drawHud() const {
  auto drawPill = [](Rectangle r, const std::string& label, Color dotColor) {
    DrawRectangleRounded(r, 0.5f, 8, withAlpha(BLACK, 0.45f));
    DrawCircleV({r.x + 22.0f, r.y + r.height * 0.5f}, 9.0f, dotColor);
    DrawTextEx(bigFont(), label.c_str(), {r.x + 40.0f, r.y + 9.0f}, 26.0f, 1.0f, WHITE);
  };

  drawPill(scalePillRect(), std::string("scale: ") + dinoScaleModeName(scaleMode_) + "  (9)", palette::LEMON);
  {
    Rectangle r = octavePillRect();
    DrawRectangleRounded(r, 0.5f, 8, withAlpha(BLACK, 0.45f));
    Color minusCol = (octaveOffset_ > kDinoOctaveMin) ? palette::CORAL : Color{110, 110, 125, 255};
    Color plusCol = (octaveOffset_ < kDinoOctaveMax) ? palette::SKY_BLUE : Color{110, 110, 125, 255};
    DrawCircleV({r.x + 24.0f, r.y + r.height * 0.5f}, 14.0f, minusCol);
    drawFlatText("-", {r.x + 24.0f, r.y + r.height * 0.5f - 1.0f}, 28.0f, WHITE, withAlpha(BLACK, 0.35f));
    DrawCircleV({r.x + r.width - 24.0f, r.y + r.height * 0.5f}, 14.0f, plusCol);
    drawFlatText("+", {r.x + r.width - 24.0f, r.y + r.height * 0.5f - 1.0f}, 28.0f, WHITE, withAlpha(BLACK, 0.35f));
    std::string octTxt = std::string("oct: ") + dinoOctaveName(octaveOffset_);
    drawFlatText(octTxt.c_str(), {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, 25.0f, WHITE,
                 withAlpha(BLACK, 0.35f));
  }
  bool groove = audio::dinoGroovePlaying();
  drawPill(beatPillRect(), std::string("beat: ") + (groove ? "Jungle Groove" : "Free Play") + "  (Tab)",
           groove ? palette::MINT : Color{170, 170, 185, 255});
  drawPill(tunePillRect(), "play tune  (0)", palette::CORAL);

  if (bannerTimer_ > 0.0f) {
    float a = clampf(bannerTimer_, 0.0f, 1.0f);
    float pop = easeOutBack(clampf((2.4f - bannerTimer_) / 0.25f, 0.0f, 1.0f));
    drawFlatText(bannerText_.c_str(), {CANVAS_W * 0.5f, 210.0f}, 96.0f * pop, withAlpha(palette::LEMON, a),
                 withAlpha(BLACK, 0.45f * a));
  }

  if (hintTimer_ > 0.0f) {
    float a = clampf(hintTimer_, 0.0f, 1.0f);
    drawFlatText("hit A-K or 1-8 to roar a scale, - / + drops or raises octaves, space for chorus",
                 {CANVAS_W * 0.5f, 94.0f}, 30.0f, withAlpha(WHITE, a), withAlpha(BLACK, 0.45f * a));
  }
}

void DinoScene::draw(const FrameInput& in) {
  (void)in;
  float beat = audio::dinoGroovePlaying() ? audio::beat() : time_ * 1.4f;
  float sx = shake_ > 0.0f ? std::sin(time_ * 70.0f) * shake_ * 18.0f : 0.0f;
  float sy = shake_ > 0.0f ? std::cos(time_ * 55.0f) * shake_ * 14.0f : 0.0f;

  // Apply gentle stomp camera shake via a clean 2D camera offset.
  Camera2D cam{};
  cam.offset = {sx, sy};
  cam.zoom = 1.0f;
  BeginMode2D(cam);

  drawBackground(beat);

  // Draw dinosaurs from back-to-front by their feet y so they layer naturally.
  std::array<int, kDinoScaleNotes> order{0, 1, 2, 3, 4, 5, 6, 7};
  std::stable_sort(order.begin(), order.end(),
                   [&](int a, int b) { return dinos_[a].pos.y < dinos_[b].pos.y; });
  for (int idx : order) drawDinosaur(dinos_[idx], time_, beat);

  drawScalePads();
  particles_.draw();
  bigText_.draw();

  EndMode2D();
  drawHud();
}
