#include "font.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace {
Font g_font{};
bool g_loaded = false;
bool g_fallback = true;

const char* kPreferred[] = {
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/TTF/CaskaydiaMonoNerdFont-Bold.ttf",
    "/usr/share/fonts/TTF/CascadiaMono-Bold.ttf",
    "/usr/share/fonts/truetype/cascadia/CascadiaMono-Bold.ttf",
    "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
};

std::string findAnyBoldFont() {
  namespace fs = std::filesystem;
  const char* roots[] = {"/usr/share/fonts", "/usr/local/share/fonts"};
  std::vector<std::string> candidates;
  for (const char* root : roots) {
    std::error_code ec;
    if (!fs::exists(root, ec)) continue;
    for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
      if (ec) break;
      const fs::path& p = it->path();
      std::string ext = p.extension().string();
      std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
      if (ext != ".ttf" && ext != ".otf") continue;
      std::string name = p.filename().string();
      if (name.find("Bold") != std::string::npos && name.find("Italic") == std::string::npos &&
          name.find("Oblique") == std::string::npos) {
        candidates.push_back(p.string());
      }
    }
  }
  if (candidates.empty()) return {};
  // Prefer plain Latin sans fonts over script-specific Noto variants.
  auto score = [](const std::string& s) {
    int v = 0;
    if (s.find("Sans") != std::string::npos) v += 2;
    if (s.find("Noto") != std::string::npos && s.find("NotoSans-") == std::string::npos) v -= 3;
    if (s.find("Mono") != std::string::npos) v -= 1;
    if (s.find("Condensed") != std::string::npos) v -= 2;
    return v;
  };
  std::sort(candidates.begin(), candidates.end(),
            [&](const std::string& a, const std::string& b) { return score(a) > score(b); });
  return candidates.front();
}
}  // namespace

void loadBigFont() {
  if (g_loaded) return;
  g_loaded = true;
  // ASCII printable range + a few symbols is all the game ever draws.
  std::vector<int> codepoints;
  for (int c = 32; c < 127; ++c) codepoints.push_back(c);
  std::string chosen;
  for (const char* path : kPreferred) {
    if (FileExists(path)) {
      chosen = path;
      break;
    }
  }
  if (chosen.empty()) chosen = findAnyBoldFont();
  if (!chosen.empty()) {
    Font f = LoadFontEx(chosen.c_str(), 192, codepoints.data(), static_cast<int>(codepoints.size()));
    if (f.texture.id != 0 && f.glyphCount > 0) {
      SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
      g_font = f;
      g_fallback = false;
      TraceLog(LOG_INFO, "PARADE: using font %s", chosen.c_str());
      return;
    }
  }
  g_font = GetFontDefault();
  g_fallback = true;
  TraceLog(LOG_WARNING, "PARADE: no system TTF found, using built-in font");
}

void unloadBigFont() {
  if (g_loaded && !g_fallback) UnloadFont(g_font);
  g_loaded = false;
  g_fallback = true;
}

const Font& bigFont() {
  if (!g_loaded) loadBigFont();
  return g_font;
}

bool bigFontIsFallback() { return g_fallback; }
