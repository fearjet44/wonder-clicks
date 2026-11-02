#include "app.hpp"

#include "audio.hpp"
#include "font.hpp"
#include "menu_scene.hpp"
#include "road_scene.hpp"
#include "shapes.hpp"
#include "shortcut_inhibit.hpp"
#include "stage_scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
constexpr float kEscToMenu = 2.0f;
constexpr float kEscToQuit = 3.0f;

// Easter egg: typing one of these (any case, anywhere in a key mash) throws a
// party for that kid. `typed` is matched lower-case, `shown` is what appears.
struct KidName {
  const char* typed;
  const char* shown;
  NameTheme theme;
};
constexpr KidName kKidNames[] = {
    {"wyatt", "WYATT", NameTheme::Stars},
    {"justin", "JUSTIN", NameTheme::Stars},
    {"charlie", "CHARLIE", NameTheme::Hearts},
    {"charlotte", "CHARLOTTE", NameTheme::Hearts},
    {"courtney", "COURTNEY", NameTheme::Hearts},
};
constexpr size_t kTypedKeep = 16;
}  // namespace

App::App(AppOptions options) : opt_(std::move(options)) {
  preferNativeWayland();
  SetTraceLogLevel(LOG_WARNING);
  unsigned flags = FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT;
  int w = opt_.windowWidth, h = opt_.windowHeight;
  if (!opt_.screenshotDir.empty()) {
    w = CANVAS_W;
    h = CANVAS_H;
  } else if (!opt_.windowed) {
    // Real fullscreen at the monitor's current mode: on Wayland/Hyprland this is
    // an xdg fullscreen request, on X11 it avoids a video-mode switch.
    flags |= FLAG_FULLSCREEN_MODE;
    w = 0;
    h = 0;
  }
  SetConfigFlags(flags);
  InitWindow(w, h, "Parade");
  SetTargetFPS(60);
  SetExitKey(KEY_NULL);  // Esc is handled with a hold timer instead
  HideCursor();

  canvas_ = LoadRenderTexture(CANVAS_W, CANVAS_H);
  SetTextureFilter(canvas_.texture, TEXTURE_FILTER_BILINEAR);
  loadBigFont();
  if (!opt_.mute) audio::init();

  if (opt_.startScene == "road") switchTo(SceneRequest::GoRoad);
  else if (opt_.startScene == "stage") switchTo(SceneRequest::GoStage);
  else switchTo(SceneRequest::GoMenu);
}

App::~App() {
  scene_.reset();
  audio::shutdown();
  unloadBigFont();
  UnloadRenderTexture(canvas_);
  shutdownShortcutInhibit();
  CloseWindow();
}

void App::switchTo(SceneRequest req) {
  switch (req) {
    case SceneRequest::GoMenu: scene_ = std::make_unique<MenuScene>(); break;
    case SceneRequest::GoRoad: scene_ = std::make_unique<RoadScene>(); break;
    case SceneRequest::GoStage: scene_ = std::make_unique<StageScene>(); break;
    case SceneRequest::Quit: quit_ = true; return;
    case SceneRequest::None: return;
  }
  current_ = req;
  escHold_ = 0.0f;
  scene_->enter();
}

Vector2 App::toCanvas(Vector2 p) const {
  float sw = static_cast<float>(GetScreenWidth()), sh = static_cast<float>(GetScreenHeight());
  float scale = std::min(sw / CANVAS_W, sh / CANVAS_H);
  float ox = (sw - CANVAS_W * scale) * 0.5f, oy = (sh - CANVAS_H * scale) * 0.5f;
  return {(p.x - ox) / scale, (p.y - oy) / scale};
}

FrameInput App::pollInput(float dt) {
  FrameInput in;
  in.dt = dt;
  in.time = time_;
  in.mouse = toCanvas(GetMousePosition());
  in.mouse.x = clampf(in.mouse.x, 0.0f, CANVAS_W);
  in.mouse.y = clampf(in.mouse.y, 0.0f, CANVAS_H);
  in.mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
  bool moved = std::fabs(in.mouse.x - lastMouse_.x) > 1.0f || std::fabs(in.mouse.y - lastMouse_.y) > 1.0f;
  lastMouse_ = in.mouse;
  if (moved || in.mouseDown) idle_ = 0.0f;
  in.idle = idle_;
  return in;
}

void App::dispatchInput(const FrameInput& in) {
  // Parent shortcuts first.
  if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_Q)) {
    quit_ = true;
    return;
  }
  if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
  if (IsKeyPressed(KEY_F1)) helpTimer_ = 6.0f;

  bool any = false;
  for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed()) {
    any = true;
    if (key == KEY_ESCAPE || key == KEY_F11 || key == KEY_F1 || key == KEY_LEFT_SUPER ||
        key == KEY_RIGHT_SUPER)
      continue;
    scene_->onKey(key);
  }
  for (int cp = GetCharPressed(); cp != 0; cp = GetCharPressed()) {
    any = true;
    scene_->onChar(cp);
    watchForNames(cp);
  }
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ||
      IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
    any = true;
    scene_->onClick(in.mouse);
  }
  if (any) idle_ = 0.0f;
}

void App::watchForNames(int cp) {
  // Only letters count; spaces and digits in between are ignored so a toddler
  // leaning on the keyboard can still land the name eventually.
  if (cp >= 'A' && cp <= 'Z') cp = cp - 'A' + 'a';
  if (cp < 'a' || cp > 'z') return;
  typed_.push_back(static_cast<char>(cp));
  if (typed_.size() > kTypedKeep) typed_.erase(0, typed_.size() - kTypedKeep);
  for (const KidName& kid : kKidNames) {
    std::string want(kid.typed);
    if (typed_.size() >= want.size() && typed_.compare(typed_.size() - want.size(), want.size(), want) == 0) {
      typed_.clear();
      scene_->onName(kid.shown, kid.theme);
      return;
    }
  }
}

void App::updateEscHold(const FrameInput& in) {
  if (IsKeyDown(KEY_ESCAPE)) {
    escHold_ += in.dt;
    idle_ = 0.0f;
    float needed = (current_ == SceneRequest::GoMenu) ? kEscToQuit : kEscToMenu;
    if (escHold_ >= needed) {
      escHold_ = 0.0f;
      if (current_ == SceneRequest::GoMenu) quit_ = true;
      else switchTo(SceneRequest::GoMenu);
    }
  } else {
    escHold_ = std::max(0.0f, escHold_ - in.dt * 3.0f);
  }
}

void App::drawCursor(const FrameInput& in) {
  Vector2 m = in.mouse;
  float wob = std::sin(time_ * 5.0f) * 6.0f;
  float press = in.mouseDown ? 0.8f : 1.0f;
  if (scene_->cursorStyle() == CURSOR_WAND) {
    Vector2 tip{m.x, m.y};
    Vector2 base{m.x + 34.0f, m.y + 54.0f};
    DrawLineEx(base, tip, 10.0f, withAlpha(BLACK, 0.3f));
    DrawLineEx(base, tip, 7.0f, Color{245, 240, 255, 255});
    DrawLineEx({base.x, base.y}, {base.x - 8.0f, base.y - 12.0f}, 7.0f, palette::HOT_PINK);
    drawStar(tip, 22.0f * press, 9.0f, time_ * 90.0f + wob, withAlpha(BLACK, 0.25f));
    drawStar({tip.x - 2.0f, tip.y - 2.0f}, 22.0f * press, 9.0f, time_ * 90.0f + wob, palette::LEMON);
    drawSparkle({tip.x + 22.0f, tip.y - 18.0f}, 7.0f + wob * 0.4f, time_ * 60.0f, WHITE);
  } else {
    drawStar({m.x + 3.0f, m.y + 3.0f}, 26.0f * press, 11.0f, wob, withAlpha(BLACK, 0.3f));
    drawStar(m, 26.0f * press, 11.0f, wob, palette::GOLDEN);
    drawStar(m, 16.0f * press, 7.0f, wob, palette::LEMON);
  }
}

void App::drawEscRing() {
  if (escHold_ <= 0.02f) return;
  float needed = (current_ == SceneRequest::GoMenu) ? kEscToQuit : kEscToMenu;
  float t = clampf(escHold_ / needed, 0.0f, 1.0f);
  Vector2 c{CANVAS_W - 110.0f, 110.0f};
  DrawCircleV(c, 78.0f, withAlpha(BLACK, 0.45f));
  DrawRing(c, 56.0f, 72.0f, 0.0f, 360.0f, 48, withAlpha(WHITE, 0.25f));
  DrawRing(c, 56.0f, 72.0f, -90.0f, -90.0f + 360.0f * t, 48, mix(palette::LEMON, palette::CORAL, t));
  const char* label = (current_ == SceneRequest::GoMenu) ? "QUIT" : "MENU";
  drawFlatText(label, c, 32.0f, WHITE, withAlpha(BLACK, 0.5f));
  drawFlatText("keep holding Esc", {c.x, c.y + 110.0f}, 26.0f, WHITE, withAlpha(BLACK, 0.5f));
}

void App::drawHelpOverlay() {
  if (helpTimer_ <= 0.0f) return;
  float a = clampf(helpTimer_, 0.0f, 1.0f);
  const char* line1 = "Grown-ups: hold Esc to go back or quit, F11 toggles fullscreen, Ctrl+Q quits now";
  Vector2 pos{CANVAS_W * 0.5f, CANVAS_H - 40.0f};
  Vector2 m = MeasureTextEx(bigFont(), line1, 26.0f, 1.0f);
  DrawRectangleRounded({pos.x - m.x * 0.5f - 24.0f, pos.y - 24.0f, m.x + 48.0f, 48.0f}, 0.5f, 8,
                       withAlpha(BLACK, 0.45f * a));
  drawFlatText(line1, pos, 26.0f, withAlpha(WHITE, a), withAlpha(BLACK, 0.0f));
}

void App::renderCanvas(const FrameInput& in) {
  BeginTextureMode(canvas_);
  ClearBackground(BLACK);
  scene_->draw(in);
  drawEscRing();
  drawHelpOverlay();
  drawCursor(in);
  EndTextureMode();
}

void App::present() {
  float sw = static_cast<float>(GetScreenWidth()), sh = static_cast<float>(GetScreenHeight());
  float scale = std::min(sw / CANVAS_W, sh / CANVAS_H);
  Rectangle src{0, 0, static_cast<float>(canvas_.texture.width), -static_cast<float>(canvas_.texture.height)};
  Rectangle dst{(sw - CANVAS_W * scale) * 0.5f, (sh - CANVAS_H * scale) * 0.5f, CANVAS_W * scale, CANVAS_H * scale};
  BeginDrawing();
  ClearBackground(BLACK);
  DrawTexturePro(canvas_.texture, src, dst, {0, 0}, 0.0f, WHITE);
  EndDrawing();
}

int App::run() {
  if (!opt_.screenshotDir.empty()) return runScreenshotMode();
  while (!quit_ && !WindowShouldClose()) {
    maintainShortcutInhibit();
    float dt = std::min(GetFrameTime(), 1.0f / 20.0f);
    time_ += dt;
    idle_ += dt;
    helpTimer_ -= dt;
    FrameInput in = pollInput(dt);
    dispatchInput(in);
    if (quit_) break;
    updateEscHold(in);
    if (quit_) break;
    audio::update(dt);
    scene_->update(in);
    if (scene_->request != SceneRequest::None) {
      SceneRequest req = scene_->request;
      scene_->request = SceneRequest::None;
      switchTo(req);
      if (quit_) break;
    }
    renderCanvas(in);
    present();
  }
  return 0;
}

int App::runScreenshotMode() {
  struct Shot {
    SceneRequest scene;
    const char* file;
  };
  const Shot shots[] = {{SceneRequest::GoMenu, "menu.png"}, {SceneRequest::GoRoad, "road.png"},
                        {SceneRequest::GoStage, "stage.png"}};
  const float dt = 1.0f / 60.0f;
  helpTimer_ = 0.0f;
  for (const Shot& shot : shots) {
    switchTo(shot.scene);
    FrameInput in;
    in.dt = dt;
    in.mouse = {CANVAS_W * 0.62f, CANVAS_H * 0.42f};
    // Feed a little scripted play so the frame is lively.
    const char* letters = "PARADE";
    for (int frame = 0; frame < 240; ++frame) {
      time_ += dt;
      in.time = time_;
      in.idle = 0.0f;
      if (frame % 25 == 0 && frame / 25 < 6) scene_->onChar(letters[frame / 25]);
      if (frame == 60) scene_->onClick({CANVAS_W * 0.3f, CANVAS_H * 0.55f});
      if (frame == 150) scene_->onKey(KEY_SPACE);
      if (frame == 195) scene_->onChar('B');
      if (frame == 205) scene_->onClick(in.mouse);
      if (frame == 215) scene_->onKey(KEY_UP);
      audio::update(dt);
      scene_->update(in);
      scene_->request = SceneRequest::None;
      renderCanvas(in);
      present();
    }
    Image img = LoadImageFromTexture(canvas_.texture);
    ImageFlipVertical(&img);
    std::string path = opt_.screenshotDir + "/" + shot.file;
    bool ok = ExportImage(img, path.c_str());
    UnloadImage(img);
    std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
  }
  return 0;
}
