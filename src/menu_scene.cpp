#include "menu_scene.hpp"

#include "audio.hpp"
#include "font.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>

void MenuScene::enter() {
  audio::stopSong();
  buttons_[0] = {{150, 300, 740, 560}, Color{60, 150, 255, 255}, "VEHICLES", "cars, trains, rockets"};
  buttons_[1] = {{1030, 300, 740, 560}, Color{175, 70, 215, 255}, "PRINCESS STAGE", "dance to the music"};
  selected_ = 0;
  paradeCars_.clear();
  const VehicleType types[] = {VehicleType::Bus, VehicleType::Car, VehicleType::Tractor, VehicleType::FireEngine};
  for (int i = 0; i < 4; ++i) {
    Vehicle v;
    v.type = types[i];
    v.color = vehicleRandomColor(v.type);
    v.scale = 0.6f;
    v.dir = 1.0f;
    v.speed = 90.0f + i * 15.0f;
    v.pos = {-200.0f - i * 420.0f, 1040.0f};
    paradeCars_.push_back(v);
  }
  for (int i = 0; i < 2; ++i) {
    dancers_[i].style = princessStyle(i);
    dancers_[i].scale = 0.6f;
    dancers_[i].dancePhase = i * 0.5f;
    dancers_[i].pos = {1400.0f + i * 160.0f, 1050.0f};
  }
}

void MenuScene::select(int index, bool silent) {
  index = ((index % 2) + 2) % 2;
  if (index != selected_) {
    selected_ = index;
    if (!silent) audio::play(Sfx::Click, 0.6f, 1.0f + index * 0.2f);
  }
}

void MenuScene::confirm() {
  audio::play(Sfx::Sparkle);
  Rectangle r = buttons_[selected_].rect;
  burstStars(particles_, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, 30);
  request = selected_ == 0 ? SceneRequest::GoRoad : SceneRequest::GoStage;
}

void MenuScene::onKey(int key) {
  switch (key) {
    case KEY_LEFT:
    case KEY_A:
    case KEY_ONE:
    case KEY_KP_1:
      select(0);
      break;
    case KEY_RIGHT:
    case KEY_D:
    case KEY_TWO:
    case KEY_KP_2:
      select(1);
      break;
    case KEY_TAB:
    case KEY_UP:
    case KEY_DOWN:
      select(selected_ + 1);
      break;
    case KEY_ENTER:
    case KEY_KP_ENTER:
    case KEY_SPACE:
      confirm();
      break;
    default:
      break;
  }
}

void MenuScene::onChar(int cp) {
  // Letters that aren't shortcuts still do something cheerful.
  if (cp == '1' || cp == '2' || cp == 'a' || cp == 'd' || cp == 'A' || cp == 'D' || cp == ' ') return;
  Vector2 at{frand(200.0f, CANVAS_W - 200.0f), frand(120.0f, 260.0f)};
  bigText_.showChar(cp, at, colorForChar(cp), 200.0f);
  burstSparkles(particles_, at, colorForChar(cp), 12);
  audio::playLetter(cp, 0.7f);
}

void MenuScene::onClick(Vector2 pos) {
  for (int i = 0; i < 2; ++i) {
    if (CheckCollisionPointRec(pos, buttons_[i].rect)) {
      select(i, true);
      confirm();
      return;
    }
  }
  burstSparkles(particles_, pos, palette::GOLDEN, 14);
  audio::play(Sfx::Pop, 0.7f, frand(0.9f, 1.3f));
}

void MenuScene::onName(const std::string& name, NameTheme theme) {
  celebration_.start(name, theme);
  for (Princess& p : dancers_) princessJump(p);
  for (Vehicle& v : paradeCars_) v.bounce = 0.3f;
  audio::play(Sfx::Horn, 0.7f, 1.2f);
}

void MenuScene::update(const FrameInput& in) {
  time_ += in.dt;
  Celebration::Event ev = celebration_.update(in.dt, particles_, bigText_);
  if (ev == Celebration::Event::Letter) {
    princessJump(dancers_[(celebration_.lettersShown() - 1) % 2]);
  } else if (ev == Celebration::Event::Finale) {
    for (Princess& p : dancers_) princessPose(p);
    for (Vehicle& v : paradeCars_) v.bounce = 0.3f;
  }
  paradeBeat_ += in.dt * 2.0f;
  for (int i = 0; i < 2; ++i) {
    bool hover = CheckCollisionPointRec(in.mouse, buttons_[i].rect);
    if (hover && in.idle < 0.1f) select(i, true);
    float target = (i == selected_) ? 1.0f : 0.0f;
    buttons_[i].grow = lerpf(buttons_[i].grow, target, 1.0f - std::pow(0.001f, in.dt));
  }
  for (Vehicle& v : paradeCars_) {
    v.age += in.dt;
    v.bounce = std::max(0.0f, v.bounce - in.dt);
    v.pos.x += v.speed * in.dt;
    if (v.pos.x > CANVAS_W + 300.0f) {
      v.pos.x = -500.0f;
      v.color = vehicleRandomColor(v.type);
    }
  }
  for (Princess& p : dancers_) updatePrincess(p, in.dt);
  particles_.update(in.dt);
  bigText_.update(in.dt);
  if (in.idle > 12.0f) {
    idleSparkle_ -= in.dt;
    if (idleSparkle_ <= 0.0f) {
      idleSparkle_ = frand(0.6f, 1.4f);
      burstSparkles(particles_, {frand(100.0f, CANVAS_W - 100.0f), frand(100.0f, CANVAS_H - 200.0f)},
                    randomCandyColor(), 10);
    }
  }
}

void MenuScene::draw(const FrameInput& in) {
  // Slowly breathing sky.
  Color top = mix(Color{70, 120, 230, 255}, Color{120, 80, 200, 255}, 0.5f + 0.5f * std::sin(time_ * 0.3f));
  Color bottom = mix(Color{255, 170, 200, 255}, Color{255, 210, 150, 255}, 0.5f + 0.5f * std::cos(time_ * 0.2f));
  DrawRectangleGradientV(0, 0, CANVAS_W, CANVAS_H, top, bottom);
  for (int i = 0; i < 18; ++i) {
    float x = std::fmod(i * 217.0f + time_ * (12.0f + i * 1.5f), CANVAS_W + 200.0f) - 100.0f;
    float y = 60.0f + (i * 131) % 900;
    float tw = 0.6f + 0.4f * std::sin(time_ * 3.0f + i);
    drawStar({x, y}, 10.0f * tw, 4.0f, time_ * 30.0f + i * 20.0f, withAlpha(WHITE, 0.5f * tw));
  }
  drawCloud({300.0f + std::sin(time_ * 0.2f) * 40.0f, 140.0f}, 60.0f, withAlpha(WHITE, 0.8f));
  drawCloud({1500.0f - std::sin(time_ * 0.15f) * 50.0f, 110.0f}, 70.0f, withAlpha(WHITE, 0.75f));

  // Title.
  float bob = std::sin(time_ * 2.0f) * 8.0f;
  drawFlatText("PARADE", {CANVAS_W * 0.5f + 6.0f, 150.0f + bob + 8.0f}, 170.0f, withAlpha(BLACK, 0.25f),
               withAlpha(BLACK, 0.0f));
  const char* letters = "PARADE";
  float totalW = MeasureTextEx(bigFont(), letters, 170.0f, 8.0f).x;
  float x = CANVAS_W * 0.5f - totalW * 0.5f;
  for (int i = 0; letters[i]; ++i) {
    char s[2] = {letters[i], 0};
    float w = MeasureTextEx(bigFont(), s, 170.0f, 8.0f).x;
    float ly = 150.0f + std::sin(time_ * 3.0f + i * 0.7f) * 10.0f;
    DrawTextEx(bigFont(), s, {x + 5.0f, ly - 85.0f + 6.0f}, 170.0f, 8.0f, withAlpha(BLACK, 0.3f));
    DrawTextEx(bigFont(), s, {x, ly - 85.0f}, 170.0f, 8.0f, rainbow(std::fmod(i / 6.0f + time_ * 0.1f, 1.0f)));
    x += w + 8.0f;
  }
  drawFlatText("pick a world", {CANVAS_W * 0.5f, 262.0f}, 40.0f, WHITE, withAlpha(BLACK, 0.35f));

  // Buttons.
  for (int i = 0; i < 2; ++i) {
    const Button& b = buttons_[i];
    float g = easeOutBack(b.grow) * 0.06f;
    Rectangle r{b.rect.x - b.rect.width * g * 0.5f, b.rect.y - b.rect.height * g * 0.5f, b.rect.width * (1 + g),
                b.rect.height * (1 + g)};
    DrawRectangleRounded({r.x + 10, r.y + 16, r.width, r.height}, 0.18f, 12, withAlpha(BLACK, 0.25f));
    DrawRectangleRounded(r, 0.18f, 12, b.color);
    DrawRectangleRounded({r.x + 14, r.y + 14, r.width - 28, r.height * 0.5f}, 0.3f, 12, withAlpha(WHITE, 0.12f));
    if (b.grow > 0.05f) {
      float glow = 0.5f + 0.5f * std::sin(time_ * 6.0f);
      DrawRectangleRounded({r.x - 12, r.y - 12, r.width + 24, r.height + 24}, 0.2f, 12,
                           withAlpha(WHITE, 0.25f * b.grow * glow));
      DrawRectangleRounded(r, 0.18f, 12, b.color);
    }
    Vector2 center{r.x + r.width * 0.5f, r.y + r.height * 0.5f};
    if (i == 0) {
      Vehicle icon;
      icon.type = VehicleType::Car;
      icon.color = Color{255, 90, 80, 255};
      icon.scale = 2.3f * (1 + g);
      icon.dir = 1.0f;
      icon.age = time_;
      icon.pos = {center.x - 20.0f, center.y + 70.0f + std::sin(time_ * 4.0f) * 4.0f};
      icon.bounce = b.grow > 0.5f ? std::fmod(time_, 0.3f) : 0.0f;
      drawVehicle(icon);
      Vehicle plane;
      plane.type = VehicleType::Plane;
      plane.color = Color{245, 245, 255, 255};
      plane.scale = 0.8f;
      plane.age = time_;
      plane.pos = {r.x + 150.0f + std::fmod(time_ * 60.0f, r.width - 220.0f), r.y + 150.0f};
      drawVehicle(plane);
    } else {
      Princess icon;
      icon.style = princessStyle(0);
      icon.scale = 1.55f * (1 + g);
      icon.lead = true;
      icon.pos = {center.x, center.y + 150.0f};
      drawPrincess(icon, time_ * 2.0f);
      for (int k = 0; k < 7; ++k) {
        float a = time_ * 1.5f + k;
        drawHeart({center.x + std::cos(a) * 280.0f, center.y - 20.0f + std::sin(a * 1.3f) * 120.0f},
                  22.0f + 6.0f * std::sin(a * 3.0f), withAlpha(WHITE, 0.6f));
      }
    }
    drawFlatText(b.title, {center.x, r.y + r.height - 86.0f}, 58.0f, WHITE, withAlpha(BLACK, 0.4f));
    drawFlatText(b.subtitle, {center.x, r.y + r.height - 38.0f}, 28.0f, withAlpha(WHITE, 0.85f),
                 withAlpha(BLACK, 0.3f));
  }

  // Bottom parade strip.
  DrawRectangle(0, 1000, CANVAS_W, 80, withAlpha(palette::INK, 0.35f));
  for (const Vehicle& v : paradeCars_) drawVehicle(v);
  for (const Princess& p : dancers_) drawPrincess(p, paradeBeat_);

  particles_.draw();
  bigText_.draw();
  drawFlatText("arrows or mouse to choose, Enter or click to go", {CANVAS_W * 0.5f, 930.0f}, 30.0f,
               withAlpha(WHITE, 0.9f), withAlpha(BLACK, 0.4f));
  (void)in;
}
