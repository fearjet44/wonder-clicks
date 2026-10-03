#include "princess.hpp"

#include "shapes.hpp"

#include <cmath>

PrincessStyle princessStyle(int index) {
  static const PrincessStyle styles[kPrincessStyles] = {
      {"Rosie", palette::HOT_PINK, Color{255, 190, 220, 255}, Color{250, 220, 90, 255}, Color{255, 224, 196, 255},
       palette::GOLDEN, palette::SKY_BLUE, Color{70, 130, 200, 255}, HairStyle::Long},
      {"Violet", palette::GRAPE, palette::LAVENDER, Color{60, 40, 40, 255}, Color{230, 190, 150, 255}, palette::GOLDEN,
       palette::HOT_PINK, Color{80, 60, 50, 255}, HairStyle::Buns},
      {"Minty", Color{50, 200, 170, 255}, palette::MINT, Color{200, 80, 50, 255}, Color{255, 230, 205, 255},
       Color{220, 220, 235, 255}, palette::CORAL, Color{60, 150, 90, 255}, HairStyle::Ponytail},
      {"Sunny", Color{255, 170, 40, 255}, palette::LEMON, Color{30, 25, 30, 255}, Color{160, 110, 80, 255},
       palette::GOLDEN, palette::MINT, Color{50, 40, 40, 255}, HairStyle::Bob},
  };
  int i = ((index % kPrincessStyles) + kPrincessStyles) % kPrincessStyles;
  return styles[i];
}

void updatePrincess(Princess& p, float dt) {
  if (p.jumpT >= 0.0f) {
    p.jumpT += dt;
    if (p.jumpT > kJumpDuration) p.jumpT = -1.0f;
  }
  if (p.spinT >= 0.0f) {
    p.spinT += dt;
    if (p.spinT > kSpinDuration) p.spinT = -1.0f;
  }
  if (p.poseT >= 0.0f) {
    p.poseT += dt;
    if (p.poseT > kPoseDuration) p.poseT = -1.0f;
  }
  if (p.moving) p.walkT += dt;
}

bool princessBusy(const Princess& p) { return p.jumpT >= 0.0f || p.spinT >= 0.0f || p.poseT >= 0.0f; }

void princessJump(Princess& p) {
  if (p.jumpT < 0.0f) p.jumpT = 0.0f;
}
void princessSpin(Princess& p) {
  if (p.spinT < 0.0f) p.spinT = 0.0f;
}
void princessPose(Princess& p) { p.poseT = 0.0f; }

Rectangle princessBounds(const Princess& p) {
  float w = 150.0f * p.scale, h = 250.0f * p.scale;
  return {p.pos.x - w * 0.5f, p.pos.y - h, w, h};
}

Vector2 princessHeadPos(const Princess& p) { return {p.pos.x, p.pos.y - 185.0f * p.scale}; }

namespace {

void drawArm(const Painter& p, const PrincessStyle& st, float shoulderX, float shoulderY, float angleDeg, float side,
             bool holdMic) {
  // angle 0 = hanging straight down, 180 = straight up; `side` mirrors outward.
  const float len = 48.0f;
  float a = angleDeg * DEG2RAD;
  float hx = shoulderX + side * std::sin(a) * len;
  float hy = shoulderY + std::cos(a) * len;
  p.line(shoulderX, shoulderY, hx, hy, 10.0f, st.skin);
  p.circle(hx, hy, 6.5f, st.skin);
  p.circle(shoulderX, shoulderY, 10.0f, st.gownAccent);
  if (holdMic) {
    float mx = hx + side * 4.0f, my = hy - 4.0f;
    p.line(mx, my, mx + side * 10.0f, my - 24.0f, 5.0f, Color{70, 70, 80, 255});
    p.circle(mx + side * 12.0f, my - 30.0f, 10.0f, Color{90, 90, 100, 255});
    p.circle(mx + side * 10.0f, my - 33.0f, 3.5f, Color{160, 160, 170, 255});
  }
}

}  // namespace

void drawPrincess(const Princess& p, float beat) {
  const PrincessStyle& st = p.style;
  float b = beat + p.dancePhase;
  float bounce = std::fabs(std::sin(b * PI_F)) * 10.0f;
  float sway = std::sin(b * PI_F) * 8.0f;
  float lift = bounce;
  float squashX = 1.0f;
  float armL = 35.0f + 40.0f * std::sin(b * PI_F);
  float armR = 35.0f + 40.0f * std::sin(b * PI_F + PI_F);
  float lean = sway * 0.3f;

  if (p.walkT > 0.0f && p.moving) {
    armL = 30.0f + 30.0f * std::sin(p.walkT * 10.0f);
    armR = 30.0f - 30.0f * std::sin(p.walkT * 10.0f);
    lift = std::fabs(std::sin(p.walkT * 10.0f)) * 8.0f;
  }
  if (p.jumpT >= 0.0f) {
    float t = p.jumpT / kJumpDuration;
    lift = 4.0f * 150.0f * t * (1.0f - t);
    armL = armR = 140.0f;
    sway = 0.0f;
  }
  if (p.spinT >= 0.0f) {
    float t = p.spinT / kSpinDuration;
    squashX = std::cos(t * PI_F * 3.0f);
    if (std::fabs(squashX) < 0.15f) squashX = squashX < 0 ? -0.15f : 0.15f;
    armL = armR = 95.0f;
    lift = 6.0f;
  }
  if (p.poseT >= 0.0f) {
    float t = easeOutBack(std::min(1.0f, p.poseT / 0.25f));
    armL = 40.0f + 120.0f * t;
    armR = 40.0f + 120.0f * t;
    lean = 10.0f * t;
    lift = 12.0f * t;
  }

  Painter pt;
  pt.origin = {p.pos.x, p.pos.y - lift};
  pt.dir = p.facing * squashX;
  pt.scale = p.scale;

  // Ground shadow stays put while she jumps.
  DrawEllipse(static_cast<int>(p.pos.x), static_cast<int>(p.pos.y + 4), 54.0f * p.scale,
              (10.0f - std::min(lift, 60.0f) * 0.08f) * p.scale, withAlpha(BLACK, 0.25f));

  // Hair that sits behind the body.
  switch (st.hairStyle) {
    case HairStyle::Long:
      pt.roundRect(-36 + lean * 0.5f, -196, 72, 96, 24, st.hair);
      break;
    case HairStyle::Ponytail: {
      float swing = std::sin(b * PI_F) * 10.0f;
      pt.ellipse(-30 + swing * 0.3f, -160, 14, 42, st.hair);
      pt.circle(-26, -196, 12, st.hair);
      break;
    }
    case HairStyle::Buns:
    case HairStyle::Bob:
      pt.ellipse(0, -184, 34, 36, st.hair);
      break;
  }

  // Shoes.
  pt.ellipse(-14, -3, 11, 5, darken(st.gownAccent, 0.2f));
  pt.ellipse(14, -3, 11, 5, darken(st.gownAccent, 0.2f));

  // Gown: trapezoid plus a rounded hem, swaying with the beat.
  float hemShift = sway;
  pt.tri({-18 + lean, -124}, {18 + lean, -124}, {64 + hemShift, -8}, st.gown);
  pt.tri({-18 + lean, -124}, {64 + hemShift, -8}, {-64 + hemShift, -8}, st.gown);
  pt.ellipse(hemShift, -8, 64, 13, st.gown);
  pt.ellipse(hemShift, -4, 64, 9, darken(st.gown, 0.25f));
  pt.tri({-6 + lean, -124}, {6 + lean, -124}, {18 + hemShift, -8}, st.gownAccent);
  pt.tri({-6 + lean, -124}, {18 + hemShift, -8}, {-18 + hemShift, -8}, st.gownAccent);
  for (int i = 0; i < 6; ++i) {
    float fy = -100.0f + i * 15.0f;
    float spread = (124.0f + fy) / 116.0f;
    float fx = lean * (1.0f - spread) + hemShift * spread;
    float sx = (i % 2 == 0 ? -1.0f : 1.0f) * (22.0f + spread * 30.0f);
    pt.circle(fx + sx, fy, 3.0f, withAlpha(WHITE, 0.8f));
  }

  // Bodice and sleeves.
  pt.roundRect(-18 + lean, -156, 36, 36, 9, st.gown);
  pt.roundRect(-10 + lean, -156, 20, 10, 4, st.gownAccent);
  pt.circle(lean, -148, 4, st.jewel);

  // Arms (left is drawn behind on the far side when facing right).
  drawArm(pt, st, -18 + lean, -148, armL, -1.0f, false);
  drawArm(pt, st, 18 + lean, -148, armR, 1.0f, p.lead);

  // Neck and head.
  pt.rect(-6 + lean, -166, 12, 12, st.skin);
  pt.circle(lean, -186, 29, st.skin);

  // Hair in front: fringe and style-specific bits.
  pt.ellipse(lean, -206, 31, 15, st.hair);
  switch (st.hairStyle) {
    case HairStyle::Long:
      pt.roundRect(-33 + lean, -206, 11, 44, 5, st.hair);
      pt.roundRect(22 + lean, -206, 11, 44, 5, st.hair);
      break;
    case HairStyle::Buns:
      pt.circle(-31 + lean, -208, 14, st.hair);
      pt.circle(31 + lean, -208, 14, st.hair);
      pt.circle(-31 + lean, -208, 5, st.jewel);
      pt.circle(31 + lean, -208, 5, st.jewel);
      break;
    case HairStyle::Ponytail:
      pt.roundRect(-33 + lean, -206, 10, 26, 5, st.hair);
      break;
    case HairStyle::Bob:
      pt.roundRect(-34 + lean, -206, 12, 40, 6, st.hair);
      pt.roundRect(22 + lean, -206, 12, 40, 6, st.hair);
      break;
  }

  // Face.
  float look = p.facing * 0.6f;
  bool blink = std::fmod(beat * 0.5f + p.dancePhase * 3.1f, 4.0f) < 0.12f;
  if (blink) {
    pt.line(-16 + lean, -188, -6 + lean, -188, 3, darken(st.skin, 0.4f));
    pt.line(6 + lean, -188, 16 + lean, -188, 3, darken(st.skin, 0.4f));
  } else {
    drawEye(pt.at(-11 + lean, -188), pt.len(6.5f), st.eyes, look * pt.dir);
    drawEye(pt.at(11 + lean, -188), pt.len(6.5f), st.eyes, look * pt.dir);
  }
  pt.circle(-19 + lean, -178, 5, withAlpha(palette::HOT_PINK, 0.45f));
  pt.circle(19 + lean, -178, 5, withAlpha(palette::HOT_PINK, 0.45f));
  float smileR = (p.poseT >= 0.0f || p.jumpT >= 0.0f) ? 11.0f : 8.0f;
  drawSmile(pt.at(lean, -178), pt.len(smileR), pt.len(3.0f), Color{200, 60, 90, 255});

  // Crown and earrings.
  drawCrown(pt.at(lean, -208), pt.len(46), pt.len(28), st.crown, st.jewel);
  pt.circle(-29 + lean, -176, 3.5f, st.jewel);
  pt.circle(29 + lean, -176, 3.5f, st.jewel);

  if (p.lead) {
    // A little floating "star" badge so the kids know which one they control.
    float twinkle = 0.8f + 0.2f * std::sin(beat * PI_F * 2.0f);
    drawStar({p.pos.x, p.pos.y - (250.0f + lift) * p.scale}, 18.0f * p.scale * twinkle, 8.0f * p.scale, beat * 40.0f,
             palette::GOLDEN);
  }
}
