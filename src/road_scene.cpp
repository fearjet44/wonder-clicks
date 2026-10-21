#include "road_scene.hpp"

#include "audio.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float kLaneA = 700.0f;   // upper lane, traffic drives left
constexpr float kLaneB = 785.0f;   // lower lane, traffic drives right
constexpr float kTrackY = 596.0f;
constexpr float kRoadTop = 632.0f;
constexpr float kRoadBottom = 802.0f;
constexpr float kRiverTop = 852.0f;
constexpr float kRiverBottom = 980.0f;
constexpr float kBoatY = 936.0f;
constexpr float kHorizon = 520.0f;
constexpr size_t kMaxVehicles = 36;

bool isRoadType(VehicleType t) {
  return t == VehicleType::Car || t == VehicleType::Truck || t == VehicleType::Bus || t == VehicleType::FireEngine ||
         t == VehicleType::Tractor;
}
}  // namespace

void RoadScene::enter() {
  audio::stopSong();
  vehicles_.clear();
  clouds_.clear();
  flowers_.clear();
  for (int i = 0; i < 5; ++i) clouds_.push_back({{frand(0, CANVAS_W), frand(60, 300)}, frand(40, 80), frand(8, 22)});
  for (int i = 0; i < 40; ++i) {
    float y = chance(0.5f) ? frand(810, 845) : frand(995, 1070);
    flowers_.push_back({{frand(0, CANVAS_W), y}, randomCandyColor(), frand(6, 11)});
  }
  player_.type = VehicleType::Car;
  player_.color = Color{235, 50, 60, 255};
  player_.pos = {CANVAS_W * 0.4f, kLaneB};
  player_.dir = 1.0f;
  player_.speed = 0.0f;
  playerTargetY_ = kLaneB;
  playerVel_ = 0.0f;
  // A couple of vehicles already on the move so the world feels alive.
  spawn(VehicleType::Bus, 600.0f, kLaneA, -1.0f);
  spawn(VehicleType::Boat, 1200.0f, kBoatY, -1.0f);
  spawn(VehicleType::Plane, 300.0f, 170.0f, 1.0f);
}

Vehicle& RoadScene::spawn(VehicleType type, float x, float y, float dir) {
  if (vehicles_.size() >= kMaxVehicles) vehicles_.erase(vehicles_.begin());
  Vehicle v;
  v.type = type;
  v.color = vehicleRandomColor(type);
  v.speed = vehicleBaseSpeed(type) * frand(0.85f, 1.15f);
  if (dir == 0.0f) dir = chance(0.5f) ? 1.0f : -1.0f;
  if (y <= -1e8f) {
    switch (type) {
      case VehicleType::Train: y = kTrackY; break;
      case VehicleType::Boat: y = kBoatY; break;
      case VehicleType::Plane: y = chance(0.5f) ? 150.0f : 240.0f; break;
      case VehicleType::Helicopter: y = chance(0.5f) ? 330.0f : 420.0f; break;
      case VehicleType::Rocket: y = 1000.0f; break;
      default: y = (dir < 0) ? kLaneA : kLaneB; break;
    }
  }
  if (isRoadType(type)) dir = (y < (kLaneA + kLaneB) * 0.5f) ? -1.0f : 1.0f;
  if (type == VehicleType::Rocket) {
    v.pos = {x <= -1e8f ? frand(250.0f, CANVAS_W - 250.0f) : x, y};
    v.vy = -60.0f;
    v.dir = 1.0f;
  } else {
    float margin = (type == VehicleType::Train) ? 120.0f : 260.0f;
    if (x <= -1e8f) {
      x = dir > 0 ? -margin : CANVAS_W + margin;
      // Queue behind anything already sitting at the entry edge of this lane
      // so vehicles don't spawn on top of each other.
      v.pos = {x, y};
      v.dir = dir;
      float need = vehicleBounds(v).width + 80.0f;
      for (const Vehicle& other : vehicles_) {
        if (other.type == VehicleType::Rocket || std::fabs(other.pos.y - y) > 1.0f || other.dir != dir) continue;
        Rectangle ob = vehicleBounds(other);
        float otherTail = dir > 0 ? ob.x : ob.x + ob.width;
        float gap = dir > 0 ? otherTail - x : x - otherTail;
        if (gap < need) x = dir > 0 ? otherTail - need : otherTail + need;
      }
    }
    v.pos = {x, y};
    v.dir = dir;
  }
  vehicles_.push_back(v);
  return vehicles_.back();
}

void RoadScene::honk(Vehicle& v, float volume) {
  v.bounce = 0.3f;
  audio::play(vehicleSound(v.type), volume, frand(0.95f, 1.05f));
  Rectangle b = vehicleBounds(v);
  Vector2 top{b.x + b.width * 0.5f, b.y};
  if (v.type == VehicleType::Boat) puffBubbles(particles_, {v.pos.x, v.pos.y}, 6);
  else burstSparkles(particles_, top, brighten(v.color, 0.3f), 8);
}

void RoadScene::announce(const Vehicle& v, int codepoint) {
  Vector2 at{frand(420.0f, CANVAS_W - 420.0f), 330.0f};
  if (codepoint > 0) bigText_.showChar(codepoint, at, colorForChar(codepoint), 340.0f);
  bigText_.show(vehicleName(v.type), {at.x, at.y + 190.0f}, WHITE, 64.0f, 1.6f);
}

void RoadScene::onChar(int cp) {
  if (cp == ' ') return;
  VehicleType type;
  if (cp >= '0' && cp <= '9') type = static_cast<VehicleType>((cp - '0' + kVehicleTypes - 1) % kVehicleTypes);
  else type = static_cast<VehicleType>(irand(0, kVehicleTypes - 1));
  Vehicle& v = spawn(type);
  announce(v, cp);
  audio::play(vehicleSound(type), 0.9f, frand(0.95f, 1.05f));
  audio::playLetter(cp, 0.35f);
  hintTimer_ = 0.0f;
}

void RoadScene::onKey(int key) {
  switch (key) {
    case KEY_SPACE:
    case KEY_ENTER:
    case KEY_KP_ENTER:
      honk(player_);
      bigText_.show("BEEP BEEP!", {player_.pos.x, player_.pos.y - 150.0f}, palette::LEMON, 70.0f, 1.0f);
      break;
    case KEY_UP:
      playerTargetY_ = kLaneA;
      audio::play(Sfx::Click, 0.5f, 1.4f);
      break;
    case KEY_DOWN:
      playerTargetY_ = kLaneB;
      audio::play(Sfx::Click, 0.5f, 1.0f);
      break;
    default:
      break;
  }
  hintTimer_ = 0.0f;
}

void RoadScene::onClick(Vector2 pos) {
  hintTimer_ = 0.0f;
  // Newest vehicles are on top, so test them first.
  for (auto it = vehicles_.rbegin(); it != vehicles_.rend(); ++it) {
    if (CheckCollisionPointRec(pos, vehicleBounds(*it))) {
      it->boost = 1.6f;
      honk(*it);
      burstStars(particles_, pos, 10);
      return;
    }
  }
  if (CheckCollisionPointRec(pos, vehicleBounds(player_))) {
    honk(player_);
    burstStars(particles_, pos, 10);
    return;
  }
  if (pos.y < kHorizon - 40.0f) {
    VehicleType t = chance(0.6f) ? VehicleType::Plane : VehicleType::Helicopter;
    float dir = pos.x < CANVAS_W * 0.5f ? 1.0f : -1.0f;
    Vehicle& v = spawn(t, -1e9f, clampf(pos.y, 110.0f, 440.0f), dir);
    announce(v, 0);
    audio::play(vehicleSound(t));
  } else if (pos.y > kRiverTop && pos.y < kRiverBottom) {
    Vehicle& v = spawn(VehicleType::Boat, -1e9f, kBoatY, pos.x < CANVAS_W * 0.5f ? 1.0f : -1.0f);
    announce(v, 0);
    audio::play(Sfx::BoatHorn);
    puffBubbles(particles_, pos, 8);
  } else if (pos.y > kRoadTop && pos.y < kRoadBottom) {
    VehicleType t = static_cast<VehicleType>(irand(0, 4));
    Vehicle& v = spawn(t, -1e9f, pos.y < (kLaneA + kLaneB) * 0.5f ? kLaneA : kLaneB);
    announce(v, 0);
    audio::play(vehicleSound(t));
  } else if (pos.y > kTrackY - 60.0f && pos.y < kRoadTop) {
    Vehicle& v = spawn(VehicleType::Train);
    announce(v, 0);
    audio::play(Sfx::Whistle);
  } else {
    // Grass: plant a flower and pop.
    flowers_.push_back({pos, randomCandyColor(), frand(8, 13)});
    if (flowers_.size() > 120) flowers_.erase(flowers_.begin());
    burstSparkles(particles_, pos, palette::LEMON, 10);
    audio::play(Sfx::Pop, 0.8f, frand(0.9f, 1.4f));
    if (chance(0.25f)) {
      Vehicle& v = spawn(VehicleType::Rocket, pos.x, 1000.0f);
      announce(v, 0);
      audio::play(Sfx::Rocket);
    }
  }
}

void RoadScene::onName(const std::string& name, NameTheme theme) {
  hintTimer_ = 0.0f;
  convoyDir_ = player_.dir;
  celebration_.start(name, theme);
  bigText_.show("HOORAY!", {CANVAS_W * 0.5f, 450.0f}, palette::LEMON, 90.0f, 2.2f);
  audio::play(Sfx::Horn, 0.9f, 1.2f);
}

void RoadScene::updateCelebration(float dt) {
  Celebration::Event ev = celebration_.update(dt, particles_, bigText_);
  if (ev == Celebration::Event::None || ev == Celebration::Event::Done) return;
  bool hearts = celebration_.theme() == NameTheme::Hearts;

  if (ev == Celebration::Event::Letter) {
    // One vehicle per letter so a convoy rolls in as the name is spelled.
    // Rockets are saved for the finale.
    int i = celebration_.lettersShown() - 1;
    VehicleType t = static_cast<VehicleType>(i % (kVehicleTypes - 1));
    Vehicle& v = spawn(t, -1e9f, -1e9f, convoyDir_);
    if (hearts) v.color = randomCandyColor();
    v.bounce = 0.3f;
    audio::play(vehicleSound(t), 0.45f, frand(0.95f, 1.1f));
    return;
  }

  // Finale: everybody honks, then a themed showpiece.
  for (Vehicle& v : vehicles_) {
    v.bounce = 0.3f;
    v.boost = 1.2f;
  }
  honk(player_, 0.9f);
  if (hearts) {
    for (int i = 0; i < 14; ++i) {
      float x = 80.0f + i * (CANVAS_W - 160.0f) / 13.0f;
      flowers_.push_back({{x + frand(-20, 20), frand(810, 845)}, randomCandyColor(), frand(10, 14)});
      flowers_.push_back({{x + frand(-20, 20), frand(995, 1070)}, randomCandyColor(), frand(10, 14)});
      burstHearts(particles_, {x, frand(650.0f, 800.0f)}, 3);
    }
    while (flowers_.size() > 120) flowers_.erase(flowers_.begin());
    Vehicle& b = spawn(VehicleType::Boat, -1e9f, kBoatY, convoyDir_);
    b.color = palette::HOT_PINK;
    audio::play(Sfx::BoatHorn, 0.8f);
    audio::play(Sfx::Pop, 0.8f, 1.3f);
  } else {
    for (int i = 0; i < 3; ++i) {
      Vehicle& r = spawn(VehicleType::Rocket, 480.0f + i * 480.0f, 1000.0f);
      r.vy = -60.0f - i * 40.0f;
    }
    audio::play(Sfx::Rocket, 1.0f);
    audio::play(Sfx::Siren, 0.5f, 1.1f);
  }
}

void RoadScene::updatePlayer(const FrameInput& in) {
  float accel = 0.0f;
  if (IsKeyDown(KEY_RIGHT)) accel += 1.0f;
  if (IsKeyDown(KEY_LEFT)) accel -= 1.0f;
  if (accel != 0.0f) hintTimer_ = 0.0f;
  playerVel_ += accel * 900.0f * in.dt;
  playerVel_ *= std::pow(0.15f, in.dt);
  playerVel_ = clampf(playerVel_, -520.0f, 520.0f);
  if (std::fabs(playerVel_) > 20.0f) player_.dir = playerVel_ > 0 ? 1.0f : -1.0f;
  player_.pos.x += playerVel_ * in.dt;
  if (player_.pos.x > CANVAS_W + 120.0f) player_.pos.x = -120.0f;
  if (player_.pos.x < -120.0f) player_.pos.x = CANVAS_W + 120.0f;
  player_.pos.y = lerpf(player_.pos.y, playerTargetY_, 1.0f - std::pow(0.002f, in.dt));
  player_.age += in.dt;
  player_.bounce = std::max(0.0f, player_.bounce - in.dt);
  if (std::fabs(playerVel_) > 300.0f && chance(in.dt * 12.0f))
    puffSmoke(particles_, {player_.pos.x - player_.dir * 70.0f, player_.pos.y - 10.0f}, withAlpha(GRAY, 0.5f), 8.0f);
}

void RoadScene::update(const FrameInput& in) {
  time_ += in.dt;
  hintTimer_ -= in.dt;
  updatePlayer(in);
  smokeTimer_ -= in.dt;
  bool smoke = smokeTimer_ <= 0.0f;
  if (smoke) smokeTimer_ = 0.09f;

  for (Vehicle& v : vehicles_) {
    v.age += in.dt;
    v.boost = std::max(0.0f, v.boost - in.dt);
    v.bounce = std::max(0.0f, v.bounce - in.dt);
    float mult = v.boost > 0.0f ? 2.6f : 1.0f;
    if (v.type == VehicleType::Rocket) {
      v.vy -= 520.0f * in.dt;
      v.pos.y += v.vy * in.dt;
      v.pos.x += std::sin(v.age * 2.0f) * 20.0f * in.dt;
      if (smoke) puffSmoke(particles_, {v.pos.x + frand(-8, 8), v.pos.y + 30.0f}, withAlpha(LIGHTGRAY, 0.8f), 18.0f);
      if (v.pos.y < -300.0f) v.alive = false;
      continue;
    }
    v.pos.x += v.dir * v.speed * mult * in.dt;
    if (v.type == VehicleType::Helicopter) v.pos.y += std::sin(v.age * 2.5f) * 18.0f * in.dt;
    if (smoke && v.type == VehicleType::Train)
      puffSmoke(particles_, {v.pos.x + v.dir * 39.0f, v.pos.y - 112.0f}, withAlpha(WHITE, 0.85f), 14.0f);
    if (smoke && v.type == VehicleType::Tractor && chance(0.6f))
      puffSmoke(particles_, {v.pos.x + v.dir * 22.0f, v.pos.y - 100.0f}, withAlpha(DARKGRAY, 0.6f), 8.0f);
    if (v.boost > 0.0f && smoke) burstSparkles(particles_, {v.pos.x - v.dir * 60.0f, v.pos.y - 40.0f}, v.color, 2);
    float margin = (v.type == VehicleType::Train) ? 520.0f : 320.0f;
    if ((v.dir > 0 && v.pos.x > CANVAS_W + margin) || (v.dir < 0 && v.pos.x < -margin)) v.alive = false;
  }
  vehicles_.erase(std::remove_if(vehicles_.begin(), vehicles_.end(), [](const Vehicle& v) { return !v.alive; }),
                  vehicles_.end());

  for (Cloud& c : clouds_) {
    c.pos.x += c.speed * in.dt;
    if (c.pos.x > CANVAS_W + 150.0f) c.pos.x = -150.0f;
  }

  // Attract mode: keep traffic flowing when nobody is pressing anything.
  if (in.idle > 8.0f) {
    idleSpawn_ -= in.dt;
    if (idleSpawn_ <= 0.0f) {
      idleSpawn_ = frand(2.0f, 4.0f);
      spawn(static_cast<VehicleType>(irand(0, kVehicleTypes - 1)));
    }
  } else {
    idleSpawn_ = 1.0f;
  }

  updateCelebration(in.dt);
  particles_.update(in.dt);
  bigText_.update(in.dt);
}

void RoadScene::drawBackground() const {
  DrawRectangleGradientV(0, 0, CANVAS_W, static_cast<int>(kHorizon), palette::SKY_TOP, palette::SKY_BOTTOM);
  // Sun with a soft glow and slowly turning rays.
  Vector2 sun{1660, 130};
  drawSoftGlow(sun, 170.0f, withAlpha(palette::SUN, 0.45f));
  for (int i = 0; i < 12; ++i) {
    float a = time_ * 0.3f + i * PI_F / 6.0f;
    DrawLineEx({sun.x + std::cos(a) * 80.0f, sun.y + std::sin(a) * 80.0f},
               {sun.x + std::cos(a) * 125.0f, sun.y + std::sin(a) * 125.0f}, 10.0f, withAlpha(palette::SUN, 0.5f));
  }
  DrawCircleV(sun, 68.0f, palette::SUN);
  drawEye({sun.x - 20.0f, sun.y - 10.0f}, 9.0f, palette::INK);
  drawEye({sun.x + 20.0f, sun.y - 10.0f}, 9.0f, palette::INK);
  drawSmile({sun.x, sun.y + 8.0f}, 22.0f, 5.0f, palette::INK);
  for (const Cloud& c : clouds_) drawCloud(c.pos, c.size, palette::CLOUD);

  // Hills.
  for (int i = 0; i < 6; ++i) {
    float x = i * 400.0f - 100.0f;
    DrawEllipse(static_cast<int>(x), static_cast<int>(kHorizon + 40.0f), 330.0f, 130.0f, palette::HILL_FAR);
  }
  for (int i = 0; i < 5; ++i) {
    float x = i * 480.0f + 120.0f;
    DrawEllipse(static_cast<int>(x), static_cast<int>(kHorizon + 60.0f), 300.0f, 110.0f, palette::HILL);
  }
  DrawRectangle(0, static_cast<int>(kHorizon + 20.0f), CANVAS_W, CANVAS_H, palette::GRASS);

  // Railway.
  DrawRectangle(0, static_cast<int>(kTrackY - 14.0f), CANVAS_W, 28, palette::GRASS_DARK);
  for (int x = -20; x < CANVAS_W; x += 34)
    DrawRectangle(x, static_cast<int>(kTrackY - 10.0f), 18, 20, palette::TRACK);
  DrawRectangle(0, static_cast<int>(kTrackY - 8.0f), CANVAS_W, 4, palette::RAIL);
  DrawRectangle(0, static_cast<int>(kTrackY + 4.0f), CANVAS_W, 4, palette::RAIL);

  // Road.
  DrawRectangle(0, static_cast<int>(kRoadTop), CANVAS_W, static_cast<int>(kRoadBottom - kRoadTop), palette::ROAD);
  DrawRectangle(0, static_cast<int>(kRoadTop), CANVAS_W, 6, WHITE);
  DrawRectangle(0, static_cast<int>(kRoadBottom) - 6, CANVAS_W, 6, WHITE);
  float dash = std::fmod(time_ * 40.0f, 80.0f);
  for (float x = -80.0f + dash; x < CANVAS_W; x += 80.0f)
    DrawRectangle(static_cast<int>(x), static_cast<int>((kRoadTop + kRoadBottom) * 0.5f) - 4, 44, 8, palette::ROAD_LINE);

  // River.
  DrawRectangleGradientV(0, static_cast<int>(kRiverTop), CANVAS_W, static_cast<int>(kRiverBottom - kRiverTop),
                         palette::RIVER_LIGHT, palette::RIVER);
  for (int row = 0; row < 4; ++row) {
    float y = kRiverTop + 22.0f + row * 30.0f;
    float phase = time_ * (30.0f + row * 10.0f) + row * 60.0f;
    for (float x = std::fmod(phase, 160.0f) - 160.0f; x < CANVAS_W; x += 160.0f)
      DrawRectangleRounded({x, y, 70.0f, 5.0f}, 1.0f, 4, withAlpha(WHITE, 0.35f));
  }
  DrawRectangle(0, static_cast<int>(kRiverTop) - 6, CANVAS_W, 8, palette::GRASS_DARK);
  DrawRectangle(0, static_cast<int>(kRiverBottom) - 2, CANVAS_W, 8, palette::GRASS_DARK);

  for (const Flower& f : flowers_) {
    DrawLineEx({f.pos.x, f.pos.y}, {f.pos.x, f.pos.y - f.size * 1.6f}, 3.0f, palette::GRASS_DARK);
    for (int k = 0; k < 5; ++k) {
      float a = k * PI_F * 2.0f / 5.0f + time_ * 0.5f;
      DrawCircleV({f.pos.x + std::cos(a) * f.size * 0.7f, f.pos.y - f.size * 1.6f + std::sin(a) * f.size * 0.7f},
                  f.size * 0.45f, f.color);
    }
    DrawCircleV({f.pos.x, f.pos.y - f.size * 1.6f}, f.size * 0.4f, palette::LEMON);
  }
}

void RoadScene::drawForeground() const {
  if (hintTimer_ > 0.0f) {
    float a = clampf(hintTimer_, 0.0f, 1.0f);
    drawFlatText("press any key to send a vehicle, arrows drive the red car, space honks",
                 {CANVAS_W * 0.5f, 60.0f}, 34.0f, withAlpha(WHITE, a), withAlpha(BLACK, 0.4f * a));
  }
}

void RoadScene::draw(const FrameInput& in) {
  (void)in;
  drawBackground();

  std::vector<const Vehicle*> order;
  order.reserve(vehicles_.size() + 1);
  for (const Vehicle& v : vehicles_) order.push_back(&v);
  order.push_back(&player_);
  std::stable_sort(order.begin(), order.end(), [](const Vehicle* a, const Vehicle* b) { return a->pos.y < b->pos.y; });
  for (const Vehicle* v : order) {
    if (v->type == VehicleType::Boat) {
      Vehicle bob = *v;
      bob.pos.y += std::sin(v->age * 2.5f) * 4.0f;
      drawVehicle(bob);
    } else {
      drawVehicle(*v);
    }
  }

  particles_.draw();
  bigText_.draw();
  drawForeground();
}
