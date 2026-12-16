#include "app.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace {
void printUsage() {
  std::puts(
      "Parade - a toddler computer-skills game\n"
      "\n"
      "Usage: parade [options]\n"
      "  --windowed            start in a resizable window instead of borderless fullscreen\n"
      "  --size WxH            window size for --windowed (default 1600x900)\n"
      "  --scene menu|road|stage|dinos  skip straight to a world\n"
      "  --mute                no audio at all\n"
      "  --names FILE          TOML file of special names (default ~/.config/parade/names.toml)\n"
      "  --screenshot DIR      render each world once to DIR/*.png and exit (headless friendly)\n"
      "  --help                this text\n"
      "\n"
      "In game: hold Esc to go back / quit, F11 toggles fullscreen, Ctrl+Q quits immediately.\n"
      "The Super key and other desktop shortcuts stay inside the game while it is focused.");
}
}  // namespace

int main(int argc, char** argv) {
  AppOptions opt;
  for (int i = 1; i < argc; ++i) {
    const char* a = argv[i];
    auto next = [&](const char* flag) -> const char* {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "%s needs a value\n", flag);
        std::exit(2);
      }
      return argv[++i];
    };
    if (std::strcmp(a, "--windowed") == 0) opt.windowed = true;
    else if (std::strcmp(a, "--mute") == 0) opt.mute = true;
    else if (std::strcmp(a, "--scene") == 0) opt.startScene = next(a);
    else if (std::strcmp(a, "--names") == 0) opt.namesConfigPath = next(a);
    else if (std::strcmp(a, "--screenshot") == 0) opt.screenshotDir = next(a);
    else if (std::strcmp(a, "--size") == 0) {
      std::string v = next(a);
      size_t x = v.find('x');
      if (x == std::string::npos) {
        std::fprintf(stderr, "--size expects WxH\n");
        return 2;
      }
      opt.windowWidth = std::stoi(v.substr(0, x));
      opt.windowHeight = std::stoi(v.substr(x + 1));
      opt.windowed = true;
    } else if (std::strcmp(a, "--help") == 0 || std::strcmp(a, "-h") == 0) {
      printUsage();
      return 0;
    } else {
      std::fprintf(stderr, "Unknown option: %s\n\n", a);
      printUsage();
      return 2;
    }
  }
  App app(opt);
  return app.run();
}
