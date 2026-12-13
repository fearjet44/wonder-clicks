#include "names_config.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void expect(bool cond, const std::string& msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << '\n';
    ++g_failures;
  }
}

void expectEqualNames(const std::vector<SpecialName>& actual,
                      const std::vector<SpecialName>& expected,
                      const std::string& context) {
  expect(actual.size() == expected.size(),
         context + ": size mismatch (" + std::to_string(actual.size()) + " vs " +
             std::to_string(expected.size()) + ")");
  if (actual.size() != expected.size()) return;
  for (std::size_t i = 0; i < actual.size(); ++i) {
    expect(actual[i].typed == expected[i].typed,
           context + " [" + std::to_string(i) + "] typed mismatch: '" + actual[i].typed + "' vs '" +
               expected[i].typed + "'");
    expect(actual[i].shown == expected[i].shown,
           context + " [" + std::to_string(i) + "] shown mismatch: '" + actual[i].shown + "' vs '" +
               expected[i].shown + "'");
    expect(actual[i].theme == expected[i].theme,
           context + " [" + std::to_string(i) + "] theme mismatch for '" + actual[i].typed + "'");
  }
}

class EnvGuard {
 public:
  explicit EnvGuard(const char* name) : name_(name) {
    if (const char* val = std::getenv(name)) {
      hadValue_ = true;
      oldValue_ = val;
    }
  }
  ~EnvGuard() {
    if (hadValue_) {
      setenv(name_.c_str(), oldValue_.c_str(), 1);
    } else {
      unsetenv(name_.c_str());
    }
  }

 private:
  std::string name_;
  bool hadValue_ = false;
  std::string oldValue_;
};

void testDefaults() {
  std::vector<SpecialName> defs = defaultSpecialNames();
  std::vector<SpecialName> expected = {
      {"wyatt", "WYATT", NameTheme::Stars},
      {"justin", "JUSTIN", NameTheme::Stars},
      {"charlie", "CHARLIE", NameTheme::Hearts},
      {"charlotte", "CHARLOTTE", NameTheme::Hearts},
      {"courtney", "COURTNEY", NameTheme::Hearts},
      {"nana", "NANA", NameTheme::Hearts},
      {"connie", "CONNIE", NameTheme::Hearts},
      {"booger", "BOOGER", NameTheme::Hearts},
      {"wings", "WINGS", NameTheme::Hearts},
  };
  expectEqualNames(defs, expected, "defaultSpecialNames");
}

void testPackagingTomlMatchesDefaults() {
  std::string path = std::string(PARADE_SOURCE_DIR) + "/packaging/names.toml";
  std::vector<std::string> warnings;
  std::vector<SpecialName> loaded = loadSpecialNames(path, &warnings);
  expect(warnings.empty(), "packaging/names.toml produced warnings");
  expectEqualNames(loaded, defaultSpecialNames(), "packaging/names.toml");
}

void testTomlParsingEdgeCases() {
  const std::string toml =
      "# Top-level before [names]\r\n"
      "Wyatt = 'stars' # inline comment\r\n"
      "\"Aunt Connie\" = \"Hearts\" # quoted key with space and mixed case\r\n"
      "\r\n"
      "[other]\r\n"
      "ignored = \"stars\"\r\n"
      "\r\n"
      "[[ignored_array]]\r\n"
      "nope = \"hearts\"\r\n"
      "\r\n"
      "[names]\r\n"
      "nana = \"STARS\"\r\n"
      "nana = \"hearts\" # duplicate overrides earlier\r\n"
      "'Booger' = heart\r\n"
      "wings = \"star\"\r\n"
      "bad_line_without_equals\r\n"
      "unknown_theme = \"sparkles\"\r\n"
      "\"unterminated = \"hearts\"\r\n"
      "\"1234\" = \"stars\"\r\n"
      "good_after_bad = \"stars\"\r\n";

  std::vector<std::string> warnings;
  std::vector<SpecialName> parsed = parseSpecialNamesToml(toml, "test.toml", &warnings);
  expect(warnings.size() == 4,
         "expected 4 warnings, got " + std::to_string(warnings.size()));

  std::vector<SpecialName> expected = {
      {"wyatt", "WYATT", NameTheme::Stars},
      {"auntconnie", "AUNT CONNIE", NameTheme::Hearts},
      {"nana", "NANA", NameTheme::Hearts},
      {"booger", "BOOGER", NameTheme::Hearts},
      {"wings", "WINGS", NameTheme::Stars},
      {"goodafterbad", "GOOD_AFTER_BAD", NameTheme::Stars},
  };
  expectEqualNames(parsed, expected, "edge cases");

  // Unquoted trailing garbage or bad value quotes
  std::vector<std::string> quoteWarnings;
  auto qParsed = parseSpecialNamesToml(
      "\"bad\" extra = \"stars\"\n"
      "nana = \"hearts\" extra\n"
      "connie = 'unterminated\n",
      "quotes.toml", &quoteWarnings);
  expect(qParsed.empty(), "malformed quoted lines should not produce entries");
  expect(quoteWarnings.size() == 3,
         "expected 3 quote warnings, got " + std::to_string(quoteWarnings.size()));
}

void testFileLoadingBehavior() {
  // 1. Missing explicit path falls back to defaults with a warning.
  std::vector<std::string> warnings;
  auto missing = loadSpecialNames("/tmp/parade_nonexistent_names_999999.toml", &warnings);
  expect(warnings.size() == 1, "missing explicit file should emit 1 warning");
  expectEqualNames(missing, defaultSpecialNames(), "missing explicit fallback");

  // 2. Existing empty / comment-only file returns empty vector with no warnings.
  std::filesystem::path tmpFile = std::filesystem::temp_directory_path() / "parade_empty_names_test.toml";
  {
    std::ofstream out(tmpFile);
    out << "# intentionally empty\n\n";
  }
  std::vector<std::string> emptyWarnings;
  auto emptyLoaded = loadSpecialNames(tmpFile.string(), &emptyWarnings);
  std::error_code ec;
  std::filesystem::remove(tmpFile, ec);
  expect(emptyWarnings.empty(), "empty config file should not warn");
  expect(emptyLoaded.empty(), "empty config file should yield 0 names");
}

void testDefaultConfigPath() {
  EnvGuard guardXdg("XDG_CONFIG_HOME");
  EnvGuard guardHome("HOME");

  setenv("HOME", "/tmp/parade-home", 1);
  setenv("XDG_CONFIG_HOME", "/tmp/parade-xdg", 1);
  expect(defaultNamesConfigPath() == std::filesystem::path("/tmp/parade-xdg/parade/names.toml"),
         "XDG_CONFIG_HOME takes precedence");

  unsetenv("XDG_CONFIG_HOME");
  expect(defaultNamesConfigPath() == std::filesystem::path("/tmp/parade-home/.config/parade/names.toml"),
         "falls back to HOME/.config/parade/names.toml");
}

void testNameMatcher() {
  // Test matching all 9 defaults with mixed case and noisy characters in between.
  NameMatcher defaultsMatcher(defaultSpecialNames());
  const std::vector<std::pair<std::string, std::pair<std::string, NameTheme>>> cases = {
      {"W1y a2t!t", {"WYATT", NameTheme::Stars}},
      {"jUsTiN", {"JUSTIN", NameTheme::Stars}},
      {"ch-ar-lie", {"CHARLIE", NameTheme::Hearts}},
      {"CHARLOTTE", {"CHARLOTTE", NameTheme::Hearts}},
      {"co urt9ney", {"COURTNEY", NameTheme::Hearts}},
      {"nA!nA", {"NANA", NameTheme::Hearts}},
      {"C0onNiE", {"CONNIE", NameTheme::Hearts}},
      {"bOoGeR", {"BOOGER", NameTheme::Hearts}},
      {"wInGs", {"WINGS", NameTheme::Hearts}},
  };
  for (const auto& tc : cases) {
    const SpecialName* hit = nullptr;
    for (unsigned char ch : tc.first) {
      hit = defaultsMatcher.feed(ch);
    }
    expect(hit != nullptr, "expected match for '" + tc.first + "'");
    if (hit) {
      expect(hit->shown == tc.second.first, "shown mismatch for '" + tc.first + "'");
      expect(hit->theme == tc.second.second, "theme mismatch for '" + tc.first + "'");
    }
    // Buffer should clear on match, so immediate non-matching char shouldn't re-trigger.
    expect(defaultsMatcher.feed('x') == nullptr, "buffer should clear after match");
  }

  // Longer suffix preference: "ana" vs "nana".
  NameMatcher suffixMatcher({
      {"ana", "ANA", NameTheme::Stars},
      {"nana", "NANA", NameTheme::Hearts},
  });
  const SpecialName* lastHit = nullptr;
  for (char ch : std::string("nana")) {
    lastHit = suffixMatcher.feed(ch);
  }
  expect(lastHit != nullptr && lastHit->shown == "NANA" && lastHit->theme == NameTheme::Hearts,
         "longer suffix 'nana' should win over 'ana'");

  // Names longer than 16 characters should still match.
  NameMatcher longMatcher({
      {"supercalifragilistic", "SUPERCALIFRAGILISTIC", NameTheme::Hearts},
  });
  const SpecialName* longHit = nullptr;
  for (char ch : std::string("zzsupercalifragilistic")) {
    longHit = longMatcher.feed(ch);
  }
  expect(longHit != nullptr && longHit->shown == "SUPERCALIFRAGILISTIC",
         "long name (>16 chars) should match");
}

}  // namespace

int main() {
  testDefaults();
  testPackagingTomlMatchesDefaults();
  testTomlParsingEdgeCases();
  testFileLoadingBehavior();
  testDefaultConfigPath();
  testNameMatcher();

  if (g_failures > 0) {
    std::cerr << g_failures << " test failure(s)\n";
    return 1;
  }
  std::cout << "All names_config tests passed.\n";
  return 0;
}
