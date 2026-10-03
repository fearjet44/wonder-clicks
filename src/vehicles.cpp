#include "vehicles.hpp"

#include "shapes.hpp"

#include <cmath>

namespace {

const Color kGlass{170, 225, 255, 255};
const Color kTire{45, 45, 55, 255};
const Color kHub{200, 200, 210, 255};
const Color kMetal{175, 180, 190, 255};
const Color kDark{60, 60, 75, 255};
const Color kHeadlight{255, 245, 160, 255};
const Color kTaillight{255, 70, 60, 255};

void wheel(const Painter& p, float lx, float ly, float r, float roll) {
  p.circle(lx, ly, r, kTire);
  p.circle(lx, ly, r * 0.58f, kHub);
  Vector2 c = p.at(lx, ly);
  float R = p.len(r) * 0.5f;
  for (int k = 0; k < 2; ++k) {
    float a = roll + k * PI_F * 0.5f;
    DrawLineEx({c.x - std::cos(a) * R, c.y - std::sin(a) * R}, {c.x + std::cos(a) * R, c.y + std::sin(a) * R},
               p.len(3.0f), kDark);
  }
  p.circle(lx, ly, r * 0.18f, kDark);
}

void shadow(const Painter& p, float halfLen, float ly = 4.0f) { p.ellipse(0, ly, halfLen, 8.0f, withAlpha(BLACK, 0.22f)); }

void drawCar(const Painter& p, const Vehicle& v, float roll) {
  shadow(p, 68);
  p.roundRect(-65, -32, 130, 30, 8, v.color);
  p.roundRect(-36, -62, 70, 36, 12, v.color);
  p.roundRect(-30, -58, 28, 24, 5, kGlass);
  p.roundRect(4, -58, 26, 24, 5, kGlass);
  p.rect(-65, -22, 130, 5, brighten(v.color, 0.35f));
  p.circle(63, -18, 6, kHeadlight);
  p.circle(-63, -18, 5, kTaillight);
  p.roundRect(-14, -24, 10, 4, 2, darken(v.color, 0.4f));
  wheel(p, -40, 0, 15, roll);
  wheel(p, 40, 0, 15, roll);
}

void drawTruck(const Painter& p, const Vehicle& v, float roll) {
  shadow(p, 108);
  Color box = brighten(v.color, 0.45f);
  p.rect(-108, -98, 150, 94, box);
  p.rect(-108, -98, 150, 10, darken(box, 0.2f));
  p.rect(-108, -44, 150, 8, darken(box, 0.15f));
  p.roundRect(44, -76, 64, 72, 8, v.color);
  p.roundRect(78, -70, 24, 30, 4, kGlass);
  p.rect(44, -30, 64, 6, brighten(v.color, 0.3f));
  p.circle(106, -22, 6, kHeadlight);
  p.rect(-110, -40, 4, 20, kTaillight);
  wheel(p, -72, 0, 17, roll);
  wheel(p, -30, 0, 17, roll);
  wheel(p, 74, 0, 17, roll);
}

void drawBus(const Painter& p, const Vehicle& v, float roll) {
  shadow(p, 122);
  p.roundRect(-122, -96, 244, 92, 14, v.color);
  for (int i = 0; i < 5; ++i) p.roundRect(-110 + i * 36.0f, -86, 28, 32, 5, kGlass);
  p.roundRect(84, -86, 30, 32, 5, kGlass);
  p.roundRect(76, -52, 28, 46, 4, darken(v.color, 0.35f));
  p.rect(-122, -46, 244, 7, darken(v.color, 0.25f));
  p.circle(120, -24, 6, kHeadlight);
  p.circle(-120, -24, 5, kTaillight);
  wheel(p, -84, 0, 18, roll);
  wheel(p, 84, 0, 18, roll);
}

void drawFireEngine(const Painter& p, const Vehicle& v, float roll) {
  shadow(p, 112);
  Color body{235, 40, 40, 255};
  p.roundRect(-112, -82, 224, 78, 8, body);
  p.roundRect(68, -76, 34, 32, 5, kGlass);
  p.rect(-112, -44, 224, 9, WHITE);
  p.rect(-104, -98, 170, 7, kMetal);
  for (int i = 0; i < 8; ++i) p.rect(-100 + i * 21.0f, -98, 4, 16, kMetal);
  p.ring(-62, -62, 6, 13, kMetal);
  bool flash = std::fmod(v.age, 0.4f) < 0.2f;
  p.roundRect(76, -96, 22, 12, 4, flash ? Color{90, 150, 255, 255} : Color{40, 80, 200, 255});
  if (flash) drawSoftGlow(p.at(87, -92), p.len(26), withAlpha(Color{120, 170, 255, 255}, 0.6f));
  p.circle(110, -24, 6, kHeadlight);
  wheel(p, -78, 0, 17, roll);
  wheel(p, -36, 0, 17, roll);
  wheel(p, 78, 0, 17, roll);
}

void drawTractor(const Painter& p, const Vehicle& v, float roll) {
  shadow(p, 70);
  p.rect(-56, -62, 104, 38, v.color);
  p.roundRect(8, -66, 58, 32, 6, v.color);
  p.roundRect(-52, -112, 54, 54, 6, darken(v.color, 0.2f));
  p.rect(-46, -106, 42, 32, kGlass);
  p.rect(18, -94, 9, 32, kDark);
  p.rect(14, -98, 17, 6, kDark);
  p.rect(-40, -70, 24, 8, kDark);
  p.circle(64, -46, 5, kHeadlight);
  wheel(p, -34, -16, 36, roll * 0.5f);
  wheel(p, 46, -6, 20, roll);
}

void drawTrain(const Painter& p, const Vehicle& v, float roll) {
  // Carriages first so the engine is drawn on top.
  const Color carColors[] = {palette::SKY_BLUE, palette::LEMON};
  for (int k = 1; k <= 2; ++k) {
    float off = -k * 150.0f;
    p.ellipse(off, 4, 70, 8, withAlpha(BLACK, 0.22f));
    p.roundRect(off - 66, -84, 132, 64, 8, carColors[k - 1]);
    p.rect(off - 66, -90, 132, 8, darken(carColors[k - 1], 0.35f));
    for (int w = 0; w < 3; ++w) p.roundRect(off - 54 + w * 40.0f, -74, 28, 26, 4, kGlass);
    p.rect(off + 66, -40, 20, 6, kDark);
    wheel(p, off - 42, 0, 13, roll);
    wheel(p, off + 42, 0, 13, roll);
  }
  shadow(p, 80);
  p.roundRect(-30, -74, 92, 48, 14, darken(v.color, 0.1f));
  p.roundRect(-74, -104, 54, 104, 6, v.color);
  p.rect(-78, -110, 62, 8, darken(v.color, 0.3f));
  p.rect(-66, -96, 34, 28, kGlass);
  p.rect(30, -104, 18, 34, kDark);
  p.rect(25, -110, 28, 9, kDark);
  p.rect(-74, -24, 150, 10, kDark);
  p.circle(60, -52, 8, kHeadlight);
  p.tri({62, -2}, {62, -24}, {86, -2}, kMetal);
  p.tri({62, -2}, {86, -2}, {62, 4}, kMetal);
  wheel(p, -52, 0, 14, roll);
  wheel(p, -16, 0, 19, roll);
  wheel(p, 24, 0, 19, roll);
  // Connecting rod between the drive wheels.
  Vector2 a = p.at(-16 + std::cos(roll) * 9, std::sin(roll) * 9);
  Vector2 b = p.at(24 + std::cos(roll) * 9, std::sin(roll) * 9);
  DrawLineEx(a, b, p.len(5), kMetal);
}

void drawBoat(const Painter& p, const Vehicle& v) {
  Color hull = v.color;
  p.rect(-72, -30, 144, 30, hull);
  p.tri({72, -30}, {72, 0}, {108, -30}, hull);
  p.tri({-72, -30}, {-72, 0}, {-92, -30}, hull);
  p.rect(-92, -32, 200, 6, darken(hull, 0.3f));
  p.rect(-72, -12, 180, 5, WHITE);
  p.roundRect(-42, -72, 74, 42, 8, palette::SNOW);
  p.roundRect(-32, -66, 22, 20, 4, kGlass);
  p.roundRect(2, -66, 22, 20, 4, kGlass);
  p.line(26, -72, 26, -118, 3, kDark);
  p.tri({26, -118}, {26, -96}, {54, -107}, palette::CORAL);
  // Water line / wake.
  p.ellipse(-100, -2, 26, 6, withAlpha(WHITE, 0.6f));
  p.ellipse(-124, 0, 18, 4, withAlpha(WHITE, 0.4f));
}

void drawPlane(const Painter& p, const Vehicle& v) {
  Color body = v.color;
  p.tri({-70, -60}, {-96, -118}, {-52, -60}, darken(body, 0.15f));
  p.rect(-100, -72, 40, 9, darken(body, 0.25f));
  p.ellipse(0, -60, 92, 24, body);
  p.rect(-92, -62, 184, 4, brighten(body, 0.35f));
  p.roundRect(-46, -56, 86, 14, 6, darken(body, 0.25f));
  for (int i = 0; i < 5; ++i) p.circle(-44 + i * 20.0f, -68, 6, kGlass);
  p.roundRect(58, -74, 26, 13, 6, kGlass);
  float spin = std::fabs(std::cos(v.age * 42.0f));
  Vector2 nose = p.at(94, -60);
  DrawLineEx({nose.x, nose.y - p.len(44.0f) * spin}, {nose.x, nose.y + p.len(44.0f) * spin}, p.len(6), kMetal);
  p.circle(94, -60, 6, kDark);
}

void drawHelicopter(const Painter& p, const Vehicle& v) {
  Color body = v.color;
  p.rect(-122, -70, 76, 15, body);
  p.tri({-122, -70}, {-122, -104}, {-98, -70}, darken(body, 0.2f));
  float tailSpin = std::cos(v.age * 50.0f);
  Vector2 tr = p.at(-124, -86);
  DrawLineEx({tr.x - p.len(14.0f) * tailSpin, tr.y - p.len(14.0f)}, {tr.x + p.len(14.0f) * tailSpin, tr.y + p.len(14.0f)},
             p.len(4), kMetal);
  p.ellipse(0, -62, 62, 34, body);
  p.ellipse(30, -66, 26, 20, kGlass);
  p.rect(-5, -104, 10, 10, kDark);
  float spin = std::cos(v.age * 32.0f);
  Vector2 mast = p.at(0, -104);
  DrawLineEx({mast.x - p.len(115.0f) * spin, mast.y}, {mast.x + p.len(115.0f) * spin, mast.y}, p.len(6),
             withAlpha(kMetal, 0.9f));
  p.line(-40, -30, -30, -14, 4, kDark);
  p.line(40, -30, 30, -14, 4, kDark);
  p.line(-50, -14, 50, -14, 5, kDark);
}

void drawRocket(const Painter& p, const Vehicle& v) {
  Color body = v.color;
  float flick = std::sin(v.age * 40.0f) * 8.0f;
  p.tri({-16, 0}, {16, 0}, {0, 48 + flick}, Color{255, 140, 40, 255});
  p.tri({-9, 0}, {9, 0}, {0, 28 + flick * 0.5f}, Color{255, 230, 120, 255});
  p.tri({-22, -40}, {-22, 0}, {-46, 12}, darken(body, 0.3f));
  p.tri({22, -40}, {22, 0}, {46, 12}, darken(body, 0.3f));
  p.roundRect(-22, -130, 44, 130, 12, body);
  p.rect(-22, -60, 44, 6, brighten(body, 0.4f));
  p.tri({-24, -128}, {24, -128}, {0, -182}, palette::CORAL);
  p.ring(0, -96, 9, 14, kMetal);
  p.circle(0, -96, 9, kGlass);
}

}  // namespace

const char* vehicleName(VehicleType t) {
  switch (t) {
    case VehicleType::Car: return "CAR";
    case VehicleType::Truck: return "TRUCK";
    case VehicleType::Bus: return "BUS";
    case VehicleType::FireEngine: return "FIRE ENGINE";
    case VehicleType::Tractor: return "TRACTOR";
    case VehicleType::Train: return "TRAIN";
    case VehicleType::Boat: return "BOAT";
    case VehicleType::Plane: return "PLANE";
    case VehicleType::Helicopter: return "HELICOPTER";
    case VehicleType::Rocket: return "ROCKET";
    case VehicleType::Count: break;
  }
  return "";
}

Sfx vehicleSound(VehicleType t) {
  switch (t) {
    case VehicleType::Car: return Sfx::Horn;
    case VehicleType::Truck: return Sfx::LowHorn;
    case VehicleType::Bus: return Sfx::LowHorn;
    case VehicleType::FireEngine: return Sfx::Siren;
    case VehicleType::Tractor: return Sfx::Putt;
    case VehicleType::Train: return Sfx::Whistle;
    case VehicleType::Boat: return Sfx::BoatHorn;
    case VehicleType::Plane: return Sfx::Whoosh;
    case VehicleType::Helicopter: return Sfx::Chop;
    case VehicleType::Rocket: return Sfx::Rocket;
    case VehicleType::Count: break;
  }
  return Sfx::Beep;
}

float vehicleBaseSpeed(VehicleType t) {
  switch (t) {
    case VehicleType::Car: return 280.0f;
    case VehicleType::Truck: return 200.0f;
    case VehicleType::Bus: return 190.0f;
    case VehicleType::FireEngine: return 330.0f;
    case VehicleType::Tractor: return 110.0f;
    case VehicleType::Train: return 230.0f;
    case VehicleType::Boat: return 120.0f;
    case VehicleType::Plane: return 360.0f;
    case VehicleType::Helicopter: return 210.0f;
    case VehicleType::Rocket: return 0.0f;
    case VehicleType::Count: break;
  }
  return 200.0f;
}

Color vehicleRandomColor(VehicleType t) {
  switch (t) {
    case VehicleType::FireEngine: return {235, 40, 40, 255};
    case VehicleType::Bus: return chance(0.6f) ? Color{255, 200, 40, 255} : randomCandyColor();
    case VehicleType::Tractor: return chance(0.6f) ? Color{60, 160, 70, 255} : randomCandyColor();
    case VehicleType::Train: return chance(0.5f) ? Color{50, 90, 180, 255} : randomCandyColor();
    default: return randomCandyColor();
  }
}

bool vehicleFlies(VehicleType t) {
  return t == VehicleType::Plane || t == VehicleType::Helicopter || t == VehicleType::Rocket;
}

Rectangle vehicleBounds(const Vehicle& v) {
  // Local extents facing right: x0, x1, y0 (top, negative), y1.
  float x0 = -70, x1 = 70, y0 = -70, y1 = 6;
  switch (v.type) {
    case VehicleType::Car: x0 = -70; x1 = 70; y0 = -66; break;
    case VehicleType::Truck: x0 = -112; x1 = 112; y0 = -100; break;
    case VehicleType::Bus: x0 = -125; x1 = 125; y0 = -100; break;
    case VehicleType::FireEngine: x0 = -115; x1 = 115; y0 = -102; break;
    case VehicleType::Tractor: x0 = -75; x1 = 70; y0 = -115; break;
    case VehicleType::Train: x0 = -370; x1 = 90; y0 = -112; break;
    case VehicleType::Boat: x0 = -95; x1 = 110; y0 = -120; break;
    case VehicleType::Plane: x0 = -100; x1 = 100; y0 = -120; y1 = -30; break;
    case VehicleType::Helicopter: x0 = -125; x1 = 115; y0 = -110; y1 = -10; break;
    case VehicleType::Rocket: x0 = -48; x1 = 48; y0 = -185; y1 = 50; break;
    case VehicleType::Count: break;
  }
  float sx0 = v.pos.x + v.dir * v.scale * x0;
  float sx1 = v.pos.x + v.dir * v.scale * x1;
  return {std::fmin(sx0, sx1), v.pos.y + v.scale * y0, std::fabs(sx1 - sx0), v.scale * (y1 - y0)};
}

void drawVehicle(const Vehicle& v) {
  Painter p;
  p.origin = v.pos;
  p.dir = v.dir;
  float squash = 1.0f + std::sin(std::min(v.bounce, 0.3f) / 0.3f * PI_F) * 0.08f;
  p.scale = v.scale * squash;
  float roll = v.pos.x / 15.0f;
  switch (v.type) {
    case VehicleType::Car: drawCar(p, v, roll); break;
    case VehicleType::Truck: drawTruck(p, v, roll); break;
    case VehicleType::Bus: drawBus(p, v, roll); break;
    case VehicleType::FireEngine: drawFireEngine(p, v, roll); break;
    case VehicleType::Tractor: drawTractor(p, v, roll); break;
    case VehicleType::Train: drawTrain(p, v, roll); break;
    case VehicleType::Boat: drawBoat(p, v); break;
    case VehicleType::Plane: drawPlane(p, v); break;
    case VehicleType::Helicopter: drawHelicopter(p, v); break;
    case VehicleType::Rocket: drawRocket(p, v); break;
    case VehicleType::Count: break;
  }
}
