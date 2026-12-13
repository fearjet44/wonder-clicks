#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// Flavour of a celebration when someone types a special name.
enum class NameTheme { Stars, Hearts };

struct SpecialName {
  std::string typed;  // lower-case ASCII letters to match
  std::string shown;  // upper-case ASCII text displayed during celebration
  NameTheme theme = NameTheme::Stars;
};

// Built-in defaults used when no user config file exists or when loading fails.
std::vector<SpecialName> defaultSpecialNames();

// Resolves $XDG_CONFIG_HOME/parade/names.toml or $HOME/.config/parade/names.toml.
std::filesystem::path defaultNamesConfigPath();

// Parses a TOML special-names file. If `warnings` is non-null, parse warnings
// are appended there; otherwise they are printed to stderr.
std::vector<SpecialName> parseSpecialNamesToml(std::string_view content,
                                               std::string_view sourceLabel = "names.toml",
                                               std::vector<std::string>* warnings = nullptr);

// Loads special names from `explicitPath` if non-empty, otherwise from
// defaultNamesConfigPath() when it exists, falling back to defaultSpecialNames().
std::vector<SpecialName> loadSpecialNames(const std::string& explicitPath = "",
                                          std::vector<std::string>* warnings = nullptr);

// Matches recently typed ASCII letters (ignoring non-letters in between)
// against a list of SpecialName entries, preferring longer suffix matches.
class NameMatcher {
 public:
  explicit NameMatcher(std::vector<SpecialName> names = {});

  const SpecialName* feed(int codepoint);
  const std::vector<SpecialName>& names() const { return names_; }

 private:
  std::vector<SpecialName> names_;
  std::string typed_;
  std::size_t maxKeep_ = 16;
};
