#include "dinosaurs.hpp"

#include "shapes.hpp"

#include <algorithm>
#include <cmath>

DinoStyle dinoStyle(int index) {
  static const DinoStyle kStyles[kDinoSpeciesCount] = {
      // 0: C (Red / Coral) - Mighty T-Rex
      {DinoSpecies::TRex, "Rexy", Color{232, 72, 72, 255}, Color{255, 220, 175, 255}, Color{255, 198, 68, 255},
       Color{238, 68, 72, 255}, 1.08f},
      // 1: D (Orange) - Tall Brontosaurus
      {DinoSpecies::Bronto, "Bronto", Color{248, 142, 48, 255}, Color{255, 232, 182, 255}, Color{255, 206, 82, 255},
       Color{250, 140, 42, 255}, 1.05f},
      // 2: E (Yellow / Gold) - Triceratops
      {DinoSpecies::Triceratops, "Trixie", Color{242, 196, 44, 255}, Color{255, 246, 194, 255}, Color{248, 118, 66, 255},
       Color{245, 198, 38, 255}, 1.02f},
      // 3: F (Green) - Stegosaurus
      {DinoSpecies::Stego, "Steggy", Color{74, 196, 94, 255}, Color{208, 248, 186, 255}, Color{255, 176, 54, 255},
       Color{68, 196, 92, 255}, 1.00f},
      // 4: G (Teal) - Ankylosaurus
      {DinoSpecies::Ankylo, "Anky", Color{38, 192, 184, 255}, Color{192, 248, 242, 255}, Color{255, 214, 72, 255},
       Color{34, 188, 186, 255}, 0.98f},
      // 5: A (Blue) - Parasaurolophus
      {DinoSpecies::Para, "Para", Color{64, 152, 248, 255}, Color{206, 236, 255, 255}, Color{255, 232, 102, 255},
       Color{62, 148, 248, 255}, 0.98f},
      // 6: B (Purple) - Pterodactyl
      {DinoSpecies::Ptero, "Ptero", Color{156, 84, 236, 255}, Color{234, 206, 255, 255}, Color{255, 142, 204, 255},
       Color{154, 80, 236, 255}, 0.95f},
      // 7: C5 (Pink) - Baby Dino Hatchling
      {DinoSpecies::Baby, "Pip", Color{244, 82, 162, 255}, Color{255, 214, 236, 255}, Color{255, 228, 92, 255},
       Color{244, 78, 160, 255}, 0.90f},
  };
  int i = ((index % kDinoSpeciesCount) + kDinoSpeciesCount) % kDinoSpeciesCount;
  return kStyles[i];
}

void updateDinosaur(Dinosaur& d, float dt) {
  if (d.roarT >= 0.0f) {
    d.roarT += dt;
    if (d.roarT > kDinoRoarDuration) d.roarT = -1.0f;
  }
  if (d.jumpT >= 0.0f) {
    d.jumpT += dt;
    if (d.jumpT > kDinoJumpDuration) d.jumpT = -1.0f;
  }
  if (d.stompT >= 0.0f) {
    d.stompT += dt;
    if (d.stompT > kDinoStompDuration) d.stompT = -1.0f;
  }
}

void dinoTriggerRoar(Dinosaur& d) { d.roarT = 0.0f; }

void dinoTriggerJump(Dinosaur& d) { d.jumpT = 0.0f; }

void dinoTriggerStomp(Dinosaur& d) { d.stompT = 0.0f; }

namespace {

float roarOpenAmount(const Dinosaur& d) {
  if (d.roarT < 0.0f) return 0.0f;
  float t = clampf(d.roarT / kDinoRoarDuration, 0.0f, 1.0f);
  if (t < 0.18f) return easeOutBack(t / 0.18f);
  if (t < 0.65f) return 1.0f;
  return 1.0f - (t - 0.65f) / 0.35f;
}

float computeLift(const Dinosaur& d, float time, float beat) {
  float lift = std::fabs(std::sin((beat + d.idlePhase) * PI_F)) * 6.0f;
  if (d.roarT >= 0.0f) {
    float t = clampf(d.roarT / kDinoRoarDuration, 0.0f, 1.0f);
    lift += std::sin(t * PI_F) * 34.0f;
  }
  if (d.jumpT >= 0.0f) {
    float t = clampf(d.jumpT / kDinoJumpDuration, 0.0f, 1.0f);
    lift += 4.0f * 95.0f * t * (1.0f - t);
  }
  if (d.style.species == DinoSpecies::Ptero) {
    lift += 86.0f + std::sin(time * 3.8f + d.idlePhase * 6.0f) * 14.0f;
  }
  return lift;
}

void drawRoarWaves(const Painter& p, float mx, float my, float roar, Color accent) {
  if (roar <= 0.12f) return;
  for (int k = 0; k < 3; ++k) {
    float r = 18.0f + k * 16.0f + roar * 14.0f;
    float alpha = clampf((0.75f - k * 0.22f) * roar, 0.0f, 0.85f);
    Vector2 c = p.at(mx + 14.0f + k * 10.0f, my - 4.0f);
    float a0 = p.dir > 0 ? -40.0f : 140.0f;
    float a1 = p.dir > 0 ? 40.0f : 220.0f;
    DrawRing(c, p.len(r - 4.0f), p.len(r), a0, a1, 14, withAlpha(accent, alpha));
  }
}

void drawCartoonEye(const Painter& p, float lx, float ly, float r, bool blink, bool roaring) {
  if (blink && !roaring) {
    p.line(lx - r * 0.8f, ly, lx + r * 0.8f, ly, 3.5f, palette::INK);
    return;
  }
  drawEye(p.at(lx, ly), p.len(r), palette::INK, 0.45f * p.dir);
  if (roaring) {
    // Happy curved eyebrow when belting out a musical note.
    p.line(lx - r * 0.7f, ly - r * 1.15f, lx + r * 0.7f, ly - r * 1.35f, 3.0f, palette::INK);
  }
}

void drawTRex(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.18f);
  // Sweeping tail.
  p.tri({-36, -64}, {-110, -84 + wag * 10.0f}, {-46, -34}, st.body);
  p.tri({-36, -64}, {-86, -54 + wag * 6.0f}, {-46, -34}, dark);
  // Back spikes along tail and back.
  for (int i = 0; i < 4; ++i) {
    float sx = -70.0f + i * 20.0f;
    float sy = -76.0f - i * 10.0f + (i == 0 ? wag * 5.0f : 0.0f);
    p.tri({sx - 7, sy + 6}, {sx, sy - 11}, {sx + 8, sy + 6}, st.accent);
  }
  // Far leg.
  p.roundRect(-34, -46, 26, 46, 10, dark);
  p.ellipse(-18, -4, 17, 7, dark);
  // Chunky body & belly.
  p.ellipse(-8, -74, 52, 46, st.body);
  p.ellipse(12, -70, 34, 34, st.belly);
  // Near leg + toes.
  p.roundRect(-10, -48, 30, 48, 12, st.body);
  p.ellipse(8, -4, 20, 8, st.body);
  p.circle(23, -3, 4.5f, palette::SNOW);
  p.circle(16, -2, 4.5f, palette::SNOW);
  // Tiny waving T-Rex arms!
  float armLift = roar * 16.0f;
  p.line(24, -84, 48, -76 - armLift, 9.0f, dark);
  p.line(28, -78, 52, -68 - armLift, 9.0f, st.body);
  p.circle(54, -68 - armLift, 4.5f, st.body);

  // Thick neck + big hinged roaring head!
  float headLift = roar * 14.0f;
  p.roundRect(2, -142 - headLift * 0.5f, 36, 54, 14, st.body);
  // Lower jaw swings down during roar.
  float jawDrop = roar * 24.0f;
  if (roar > 0.05f) {
    p.roundRect(14, -142 - headLift + jawDrop * 0.72f, 62, 22, 10, dark);
    // Open mouth interior + cheerful pink tongue + cartoon teeth!
    p.ellipse(48, -142 - headLift + jawDrop * 0.35f, 25, 10.0f + jawDrop * 0.42f, Color{150, 34, 56, 255});
    p.ellipse(52, -135 - headLift + jawDrop * 0.58f, 15, 6.5f, palette::CANDY_PINK);
    for (int i = 0; i < 3; ++i) {
      float tx = 36.0f + i * 14.0f;
      p.tri({tx - 4, -146 - headLift}, {tx + 4, -146 - headLift}, {tx, -137 - headLift}, WHITE);
    }
  } else {
    p.roundRect(16, -148 - headLift, 58, 18, 9, dark);
  }
  // Upper skull & snout.
  p.roundRect(8, -182 - headLift, 76, 42, 18, st.body);
  p.circle(68, -166 - headLift, 3.8f, dark);  // nostril
  if (roar <= 0.05f) {
    drawSmile(p.at(50, -150 - headLift), p.len(14.0f), p.len(3.5f), dark);
  }
  drawCartoonEye(p, 34, -166 - headLift, 11.5f, blink, roar > 0.1f);
  p.circle(46, -152 - headLift, 6.0f, withAlpha(palette::HOT_PINK, 0.35f));
  drawRoarWaves(p, 84, -146 - headLift, roar, st.accent);
}

void drawBronto(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.16f);
  // Sweeping tail.
  p.tri({-36, -66}, {-104, -44 + wag * 12.0f}, {-42, -38}, st.body);
  // Four sturdy pillar legs.
  p.roundRect(-48, -50, 22, 50, 9, dark);
  p.roundRect(8, -50, 22, 50, 9, dark);
  // Big round sauropod body + spots.
  p.ellipse(-10, -76, 56, 40, st.body);
  p.ellipse(-6, -64, 42, 24, st.belly);
  p.circle(-28, -92, 9.0f, st.accent);
  p.circle(-8, -98, 7.0f, st.accent);
  p.circle(-40, -78, 6.0f, st.accent);
  // Near legs.
  p.roundRect(-36, -48, 24, 48, 10, st.body);
  p.roundRect(20, -48, 24, 48, 10, st.body);
  p.circle(-16, -5, 4.0f, palette::SNOW);
  p.circle(40, -5, 4.0f, palette::SNOW);

  // Tall graceful neck stretching up when roaring!
  float neckReach = roar * 24.0f;
  float neckSway = wag * 6.0f;
  p.line(26, -86, 40 + neckSway, -182 - neckReach, 26.0f, st.body);
  p.line(31, -86, 44 + neckSway, -178 - neckReach, 10.0f, st.belly);

  // Friendly round head at the top of the long neck.
  float hx = 48.0f + neckSway;
  float hy = -194.0f - neckReach;
  if (roar > 0.05f) {
    float jaw = roar * 18.0f;
    p.ellipse(hx + 16, hy + 10 + jaw * 0.5f, 20, 10.0f + jaw * 0.35f, Color{150, 34, 56, 255});
    p.ellipse(hx + 18, hy + 14 + jaw * 0.55f, 12, 5.5f, palette::CANDY_PINK);
    p.roundRect(hx - 4, hy + 8 + jaw * 0.7f, 38, 14, 7, dark);
  }
  p.ellipse(hx + 4, hy, 32, 22, st.body);
  p.circle(hx + 26, hy - 4, 3.0f, dark);
  drawCartoonEye(p, hx + 2, hy - 6, 9.5f, blink, roar > 0.1f);
  p.circle(hx + 12, hy + 4, 5.0f, withAlpha(palette::HOT_PINK, 0.35f));
  if (roar <= 0.05f) drawSmile(p.at(hx + 16, hy + 4), p.len(11.0f), p.len(3.0f), dark);
  drawRoarWaves(p, hx + 40, hy + 4, roar, st.accent);
}

void drawTriceratops(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.18f);
  // Short stubby tail.
  p.tri({-44, -62}, {-92, -52 + wag * 10.0f}, {-46, -40}, st.body);
  // Far legs.
  p.roundRect(-44, -46, 22, 46, 9, dark);
  p.roundRect(6, -46, 22, 46, 9, dark);
  // Sturdy body.
  p.ellipse(-10, -72, 54, 38, st.body);
  p.ellipse(-4, -60, 40, 22, st.belly);
  // Near legs.
  p.roundRect(-32, -44, 24, 44, 10, st.body);
  p.roundRect(18, -44, 24, 44, 10, st.body);

  // Decorative scalloped frill behind the head!
  float lift = roar * 14.0f;
  p.ellipse(24, -106 - lift, 32, 42, st.accent);
  for (int i = 0; i < 5; ++i) {
    float a = (-70.0f + i * 32.0f) * DEG2RAD;
    p.circle(24 + std::cos(a) * 28.0f, -106 - lift + std::sin(a) * 38.0f, 8.5f, st.accent);
    p.circle(24 + std::cos(a) * 22.0f, -106 - lift + std::sin(a) * 30.0f, 4.0f, st.belly);
  }
  p.ellipse(30, -102 - lift, 24, 32, st.body);

  // Head + snout + open roaring beak.
  if (roar > 0.05f) {
    float jaw = roar * 18.0f;
    p.ellipse(66, -86 - lift + jaw * 0.35f, 18, 9.0f + jaw * 0.38f, Color{150, 34, 56, 255});
    p.ellipse(68, -82 - lift + jaw * 0.55f, 11, 5.0f, palette::CANDY_PINK);
    p.roundRect(42, -84 - lift + jaw * 0.7f, 38, 15, 7, dark);
  }
  p.ellipse(54, -98 - lift, 34, 24, st.body);
  // Three iconic cream horns!
  p.tri({32, -118 - lift}, {46, -122 - lift}, {66, -150 - lift}, palette::SNOW);
  p.tri({42, -116 - lift}, {54, -118 - lift}, {76, -142 - lift}, brighten(palette::LEMON, 0.45f));
  p.tri({70, -106 - lift}, {80, -104 - lift}, {88, -122 - lift}, palette::SNOW);

  drawCartoonEye(p, 48, -104 - lift, 10.0f, blink, roar > 0.1f);
  p.circle(58, -92 - lift, 5.5f, withAlpha(palette::HOT_PINK, 0.35f));
  if (roar <= 0.05f) drawSmile(p.at(64, -92 - lift), p.len(12.0f), p.len(3.0f), dark);
  drawRoarWaves(p, 88, -92 - lift, roar, st.accent);
}

void drawStego(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.18f);
  // Arched back plates (diamond shapes glowing slightly when roaring!).
  Color plateCol = roar > 0.1f ? brighten(st.accent, 0.25f) : st.accent;
  const float px[] = {-44, -22, 0, 22, 40};
  const float py[] = {-96, -114, -120, -110, -94};
  const float ps[] = {16, 22, 25, 20, 15};
  for (int i = 0; i < 5; ++i) {
    float pop = roar * 6.0f;
    p.tri({px[i] - ps[i] * 0.65f, py[i] + 10}, {px[i], py[i] - ps[i] - pop}, {px[i] + ps[i] * 0.65f, py[i] + 10},
          plateCol);
  }
  // Spiked thagomizer tail.
  float tailY = -56.0f + wag * 14.0f;
  p.tri({-44, -64}, {-98, tailY}, {-46, -38}, st.body);
  p.tri({-82, tailY + 4}, {-90, tailY - 16}, {-74, tailY + 2}, palette::SNOW);
  p.tri({-92, tailY + 6}, {-102, tailY - 12}, {-84, tailY + 4}, palette::SNOW);

  // Far legs.
  p.roundRect(-42, -46, 22, 46, 9, dark);
  p.roundRect(10, -44, 20, 44, 9, dark);
  // Cozy arched body.
  p.ellipse(-4, -74, 56, 42, st.body);
  p.ellipse(0, -58, 42, 22, st.belly);
  // Near legs.
  p.roundRect(-30, -44, 24, 44, 10, st.body);
  p.roundRect(22, -42, 22, 42, 10, st.body);

  // Friendly small head reaching forward.
  float lift = roar * 16.0f;
  p.line(34, -74, 58, -88 - lift, 22.0f, st.body);
  if (roar > 0.05f) {
    float jaw = roar * 16.0f;
    p.ellipse(72, -84 - lift + jaw * 0.35f, 16, 8.0f + jaw * 0.35f, Color{150, 34, 56, 255});
    p.ellipse(74, -80 - lift + jaw * 0.55f, 10, 4.5f, palette::CANDY_PINK);
    p.roundRect(54, -82 - lift + jaw * 0.7f, 32, 13, 6, dark);
  }
  p.ellipse(66, -92 - lift, 25, 18, st.body);
  drawCartoonEye(p, 62, -97 - lift, 8.5f, blink, roar > 0.1f);
  p.circle(72, -88 - lift, 4.5f, withAlpha(palette::HOT_PINK, 0.35f));
  if (roar <= 0.05f) drawSmile(p.at(74, -88 - lift), p.len(10.0f), p.len(3.0f), dark);
  drawRoarWaves(p, 92, -88 - lift, roar, st.accent);
}

void drawAnkylo(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.18f);
  // Club tail swinging happily!
  float tailY = -42.0f + wag * 14.0f - roar * 12.0f;
  p.line(-44, -44, -88, tailY, 13.0f, st.body);
  p.ellipse(-94, tailY, 18, 13, st.accent);
  p.circle(-98, tailY - 4, 4.5f, brighten(st.accent, 0.35f));

  // Far legs.
  p.roundRect(-42, -38, 22, 38, 9, dark);
  p.roundRect(12, -38, 22, 38, 9, dark);
  // Armored dome shell + cute golden studs.
  p.ellipse(-4, -56, 58, 36, st.body);
  p.ellipse(-4, -42, 48, 18, st.belly);
  for (int i = 0; i < 5; ++i) {
    float sx = -38.0f + i * 18.0f;
    float sy = -76.0f - std::sin((i + 0.5f) / 5.0f * PI_F) * 14.0f;
    p.tri({sx - 7, sy + 6}, {sx, sy - 9 - roar * 4.0f}, {sx + 7, sy + 6}, st.accent);
  }
  for (int i = 0; i < 4; ++i) p.circle(-30.0f + i * 20.0f, -64.0f, 5.5f, st.accent);
  // Near legs.
  p.roundRect(-30, -36, 24, 36, 10, st.body);
  p.roundRect(22, -36, 24, 36, 10, st.body);

  // Cute armored head.
  float lift = roar * 14.0f;
  if (roar > 0.05f) {
    float jaw = roar * 16.0f;
    p.ellipse(70, -58 - lift + jaw * 0.35f, 17, 8.0f + jaw * 0.35f, Color{150, 34, 56, 255});
    p.ellipse(72, -54 - lift + jaw * 0.55f, 10, 4.5f, palette::CANDY_PINK);
    p.roundRect(48, -56 - lift + jaw * 0.7f, 34, 14, 7, dark);
  }
  p.roundRect(38, -86 - lift, 48, 32, 14, st.body);
  p.tri({40, -84 - lift}, {32, -96 - lift}, {48, -86 - lift}, st.accent);
  drawCartoonEye(p, 58, -74 - lift, 9.5f, blink, roar > 0.1f);
  p.circle(68, -64 - lift, 5.0f, withAlpha(palette::HOT_PINK, 0.35f));
  if (roar <= 0.05f) drawSmile(p.at(68, -64 - lift), p.len(11.0f), p.len(3.0f), dark);
  drawRoarWaves(p, 90, -64 - lift, roar, st.accent);
}

void drawPara(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.18f);
  // Long musical-dino tail.
  p.tri({-28, -58}, {-98, -72 + wag * 12.0f}, {-36, -34}, st.body);
  // Far leg.
  p.roundRect(-24, -48, 22, 48, 9, dark);
  // Upright pear body + belly stripe.
  p.ellipse(-2, -74, 42, 44, st.body);
  p.ellipse(12, -70, 26, 32, st.belly);
  // Near leg.
  p.roundRect(-2, -46, 24, 46, 10, st.body);
  p.ellipse(12, -4, 18, 7, st.body);
  // Little front arms clapping/waving.
  p.line(22, -84, 44, -74 - roar * 16.0f, 8.5f, st.body);

  // Graceful neck + iconic musical Parasaurolophus crest!
  float lift = roar * 18.0f;
  p.line(12, -104, 26, -150 - lift, 24.0f, st.body);
  // Sweeping musical horn-crest curving backward!
  p.line(26, -162 - lift, -28, -196 - lift, 14.0f, st.accent);
  p.circle(-28, -196 - lift, 7.5f, brighten(st.accent, 0.2f));
  if (roar > 0.1f) {
    drawSoftGlow(p.at(-28, -196 - lift), p.len(22.0f * roar), withAlpha(st.accent, 0.6f));
  }

  // Singing duckbill head.
  if (roar > 0.05f) {
    float jaw = roar * 18.0f;
    p.ellipse(54, -148 - lift + jaw * 0.35f, 18, 8.0f + jaw * 0.38f, Color{150, 34, 56, 255});
    p.ellipse(56, -144 - lift + jaw * 0.55f, 11, 5.0f, palette::CANDY_PINK);
    p.roundRect(28, -146 - lift + jaw * 0.7f, 40, 14, 7, dark);
  }
  p.ellipse(38, -158 - lift, 32, 20, st.body);
  drawCartoonEye(p, 34, -164 - lift, 9.5f, blink, roar > 0.1f);
  p.circle(44, -154 - lift, 5.0f, withAlpha(palette::HOT_PINK, 0.35f));
  if (roar <= 0.05f) drawSmile(p.at(50, -154 - lift), p.len(11.0f), p.len(3.0f), dark);
  drawRoarWaves(p, 74, -152 - lift, roar, st.accent);
}

void drawPtero(const Painter& p, const DinoStyle& st, float roar, float time, bool blink) {
  Color dark = darken(st.body, 0.18f);
  float flapSpeed = roar > 0.05f ? 14.0f : 5.5f;
  float flap = std::sin(time * flapSpeed) * (roar > 0.05f ? 34.0f : 22.0f);

  // Far wing.
  p.tri({-8, -68}, {-84, -112 - flap}, {-34, -44}, dark);
  p.tri({-8, -68}, {-70, -96 - flap}, {-26, -50}, st.accent);

  // Cute dangling feet.
  p.line(-12, -38, -18, -18, 5.0f, st.accent);
  p.line(2, -38, -2, -18, 5.0f, st.accent);

  // Plump flying body.
  p.ellipse(0, -64, 30, 34, st.body);
  p.ellipse(6, -60, 18, 24, st.belly);

  // Near wing.
  p.tri({10, -66}, {88, -108 - flap}, {34, -42}, st.body);
  p.tri({10, -66}, {72, -92 - flap}, {26, -48}, st.accent);

  // Crested head + big musical beak!
  float lift = roar * 14.0f;
  p.tri({12, -104 - lift}, {-34, -126 - lift}, {4, -84 - lift}, st.body);  // head crest
  p.circle(12, -98 - lift, 22, st.body);

  // Upper & lower beak open wide when singing!
  float beakOpen = roar * 18.0f;
  p.tri({26, -108 - lift}, {76, -98 - lift - beakOpen * 0.4f}, {26, -92 - lift}, st.accent);
  p.tri({24, -92 - lift}, {70, -86 - lift + beakOpen}, {24, -82 - lift + beakOpen * 0.5f}, darken(st.accent, 0.15f));
  if (roar > 0.05f) {
    p.tri({28, -94 - lift}, {64, -90 - lift + beakOpen * 0.4f}, {28, -84 - lift + beakOpen * 0.5f},
          Color{150, 34, 56, 255});
  }
  drawCartoonEye(p, 16, -102 - lift, 9.5f, blink, roar > 0.1f);
  p.circle(22, -92 - lift, 4.5f, withAlpha(palette::HOT_PINK, 0.4f));
  drawRoarWaves(p, 78, -92 - lift, roar, st.belly);
}

void drawBaby(const Painter& p, const DinoStyle& st, float roar, float wag, bool blink) {
  Color dark = darken(st.body, 0.16f);
  Color shell = Color{252, 246, 232, 255};
  Color shellShade = Color{228, 218, 198, 255};

  // Tiny wiggly tail.
  p.tri({-24, -36}, {-62, -48 + wag * 14.0f}, {-26, -20}, st.body);
  // Adorable round baby body.
  p.ellipse(0, -46, 34, 32, st.body);
  p.ellipse(6, -42, 22, 22, st.belly);
  // Cute cracked eggshell diaper/cup around the bottom!
  p.ellipse(0, -18, 38, 18, shellShade);
  p.ellipse(0, -22, 36, 16, shell);
  for (int i = 0; i < 4; ++i) {
    float sx = -27.0f + i * 18.0f;
    p.tri({sx - 9, -22}, {sx, -38}, {sx + 9, -22}, shell);
  }
  // Tiny waving paws.
  p.line(-26, -54, -44, -64 - roar * 16.0f, 8.0f, st.body);
  p.line(26, -54, 44, -64 - roar * 16.0f, 8.0f, st.body);

  // Oversized super-cute baby head!
  float lift = roar * 16.0f;
  p.circle(4, -92 - lift, 32, st.body);
  // Little eggshell hat fragment perched on top!
  p.tri({-14, -118 - lift}, {4, -138 - lift}, {22, -118 - lift}, shell);
  p.circle(4, -124 - lift, 4.5f, st.accent);

  // Big sparkling baby eyes + rosy cheeks!
  drawCartoonEye(p, -8, -96 - lift, 10.5f, blink, roar > 0.1f);
  drawCartoonEye(p, 18, -96 - lift, 10.5f, blink, roar > 0.1f);
  p.circle(-18, -84 - lift, 6.0f, withAlpha(palette::HOT_PINK, 0.45f));
  p.circle(26, -84 - lift, 6.0f, withAlpha(palette::HOT_PINK, 0.45f));

  if (roar > 0.05f) {
    float r = 9.0f + roar * 10.0f;
    p.ellipse(6, -78 - lift, r * 1.15f, r, Color{150, 34, 56, 255});
    p.ellipse(6, -74 - lift + r * 0.25f, r * 0.7f, r * 0.45f, palette::CANDY_PINK);
  } else {
    drawSmile(p.at(6, -84 - lift), p.len(11.0f), p.len(3.2f), dark);
  }
  drawRoarWaves(p, 40, -82 - lift, roar, st.accent);
}

}  // namespace

Rectangle dinoBounds(const Dinosaur& d) {
  float s = d.scale * d.style.baseScale;
  float w = 185.0f * s;
  float h = (d.style.species == DinoSpecies::Bronto) ? 255.0f * s : 225.0f * s;
  float topOff = (d.style.species == DinoSpecies::Ptero) ? 75.0f * s : 0.0f;
  return {d.pos.x - w * 0.5f, d.pos.y - h - topOff, w, h + topOff * 0.5f};
}

Vector2 dinoMouthPos(const Dinosaur& d) {
  float s = d.scale * d.style.baseScale;
  float lx = 60.0f, ly = -120.0f;
  switch (d.style.species) {
    case DinoSpecies::TRex: lx = 74.0f; ly = -152.0f; break;
    case DinoSpecies::Bronto: lx = 76.0f; ly = -205.0f; break;
    case DinoSpecies::Triceratops: lx = 78.0f; ly = -96.0f; break;
    case DinoSpecies::Stego: lx = 84.0f; ly = -92.0f; break;
    case DinoSpecies::Ankylo: lx = 80.0f; ly = -68.0f; break;
    case DinoSpecies::Para: lx = 66.0f; ly = -158.0f; break;
    case DinoSpecies::Ptero: lx = 68.0f; ly = -176.0f; break;
    case DinoSpecies::Baby: lx = 18.0f; ly = -94.0f; break;
    case DinoSpecies::Count: break;
  }
  return {d.pos.x + d.facing * lx * s, d.pos.y + ly * s};
}

void drawDinosaur(const Dinosaur& d, float time, float beat) {
  float roar = roarOpenAmount(d);
  float lift = computeLift(d, time, beat);
  float stompSquash = 0.0f;
  if (d.stompT >= 0.0f) {
    float t = clampf(d.stompT / kDinoStompDuration, 0.0f, 1.0f);
    stompSquash = std::sin(t * PI_F) * 0.14f;
  }
  float s = d.scale * d.style.baseScale * (1.0f + roar * 0.07f - stompSquash * 0.5f);
  float wag = std::sin(time * (roar > 0.05f ? 14.0f : 3.2f) + d.idlePhase * 6.0f);
  bool blink = std::fmod(time * 0.9f + d.idlePhase * 3.7f, 4.3f) < 0.13f;

  // Ground shadow stays anchored on the grass even while jumping or hovering.
  float shadowScale = clampf(1.0f - lift / 260.0f, 0.45f, 1.0f);
  DrawEllipse(static_cast<int>(d.pos.x), static_cast<int>(d.pos.y + 4.0f), 68.0f * s * shadowScale,
              13.0f * s * shadowScale, withAlpha(BLACK, 0.24f));

  // Soft glowing spotlight ring under the dinosaur while roaring or highlighted.
  if (roar > 0.05f || d.highlighted) {
    float a = std::max(roar * 0.55f, d.highlighted ? 0.25f : 0.0f);
    DrawEllipse(static_cast<int>(d.pos.x), static_cast<int>(d.pos.y + 2.0f), 84.0f * s, 18.0f * s,
                withAlpha(d.style.keyColor, a));
  }

  Painter pt;
  pt.origin = {d.pos.x, d.pos.y - lift + stompSquash * 30.0f};
  pt.dir = d.facing;
  pt.scale = s;

  switch (d.style.species) {
    case DinoSpecies::TRex: drawTRex(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Bronto: drawBronto(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Triceratops: drawTriceratops(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Stego: drawStego(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Ankylo: drawAnkylo(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Para: drawPara(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Ptero: drawPtero(pt, d.style, roar, time, blink); break;
    case DinoSpecies::Baby: drawBaby(pt, d.style, roar, wag, blink); break;
    case DinoSpecies::Count: break;
  }
}
