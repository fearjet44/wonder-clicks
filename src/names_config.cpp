#include "names_config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>

namespace {

bool isAsciiSpace(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

std::string_view trimView(std::string_view sv) {
  while (!sv.empty() && isAsciiSpace(sv.front())) sv.remove_prefix(1);
  while (!sv.empty() && isAsciiSpace(sv.back())) sv.remove_suffix(1);
  return sv;
}

std::string toLowerAscii(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (char ch : sv) {
    unsigned char uc = static_cast<unsigned char>(ch);
    out.push_back(static_cast<char>(std::tolower(uc)));
  }
  return out;
}

void emitWarning(std::vector<std::string>* warnings, const std::string& msg) {
  if (warnings) {
    warnings->push_back(msg);
  } else {
    std::fprintf(stderr, "parade: %s\n", msg.c_str());
  }
}

std::string formatLineWarning(std::string_view sourceLabel, std::size_t lineNo, std::string_view detail) {
  return std::string(sourceLabel) + ":" + std::to_string(lineNo) + ": " + std::string(detail);
}

// Strips `# ...` comments outside single or double quotes.
std::string_view stripInlineComment(std::string_view line) {
  bool inDouble = false;
  bool inSingle = false;
  bool escape = false;
  for (std::size_t i = 0; i < line.size(); ++i) {
    char c = line[i];
    if (inDouble) {
      if (escape) {
        escape = false;
      } else if (c == '\\') {
        escape = true;
      } else if (c == '"') {
        inDouble = false;
      }
    } else if (inSingle) {
      if (c == '\'') {
        inSingle = false;
      }
    } else {
      if (c == '"') {
        inDouble = true;
      } else if (c == '\'') {
        inSingle = true;
      } else if (c == '#') {
        return line.substr(0, i);
      }
    }
  }
  return line;
}

// Finds the first `=` outside quotes, or npos if none.
std::size_t findEqualsOutsideQuotes(std::string_view line) {
  bool inDouble = false;
  bool inSingle = false;
  bool escape = false;
  for (std::size_t i = 0; i < line.size(); ++i) {
    char c = line[i];
    if (inDouble) {
      if (escape) {
        escape = false;
      } else if (c == '\\') {
        escape = true;
      } else if (c == '"') {
        inDouble = false;
      }
    } else if (inSingle) {
      if (c == '\'') {
        inSingle = false;
      }
    } else {
      if (c == '"') {
        inDouble = true;
      } else if (c == '\'') {
        inSingle = true;
      } else if (c == '=') {
        return i;
      }
    }
  }
  return std::string_view::npos;
}

bool parseQuotedOrBareToken(std::string_view token, bool allowBareKeyCharsOnly, std::string& out,
                            std::string& error) {
  token = trimView(token);
  if (token.empty()) {
    error = "empty token";
    return false;
  }

  if (token.front() == '"') {
    out.clear();
    bool escape = false;
    std::size_t i = 1;
    bool closed = false;
    for (; i < token.size(); ++i) {
      char c = token[i];
      if (escape) {
        if (c == '\\' || c == '"') {
          out.push_back(c);
        } else if (c == 't') {
          out.push_back('\t');
        } else if (c == 'n') {
          out.push_back('\n');
        } else if (c == 'r') {
          out.push_back('\r');
        } else {
          out.push_back(c);
        }
        escape = false;
      } else if (c == '\\') {
        escape = true;
      } else if (c == '"') {
        closed = true;
        ++i;
        break;
      } else {
        out.push_back(c);
      }
    }
    if (!closed || escape) {
      error = "unterminated double-quoted string";
      return false;
    }
    if (!trimView(token.substr(i)).empty()) {
      error = "unexpected trailing characters after closing quote";
      return false;
    }
    return true;
  }

  if (token.front() == '\'') {
    std::size_t closePos = token.find('\'', 1);
    if (closePos == std::string_view::npos) {
      error = "unterminated single-quoted string";
      return false;
    }
    if (!trimView(token.substr(closePos + 1)).empty()) {
      error = "unexpected trailing characters after closing quote";
      return false;
    }
    out.assign(token.substr(1, closePos - 1));
    return true;
  }

  if (allowBareKeyCharsOnly) {
    for (char c : token) {
      unsigned char uc = static_cast<unsigned char>(c);
      if (!std::isalnum(uc) && c != '_' && c != '-') {
        error = "invalid character in bare key";
        return false;
      }
    }
  } else {
    for (char c : token) {
      if (isAsciiSpace(c) || c == '"' || c == '\'') {
        error = "unexpected character in bare value";
        return false;
      }
    }
  }

  out.assign(token);
  return true;
}

bool parseTheme(std::string_view raw, NameTheme& out) {
  std::string lower = toLowerAscii(trimView(raw));
  if (lower == "stars" || lower == "star") {
    out = NameTheme::Stars;
    return true;
  }
  if (lower == "hearts" || lower == "heart") {
    out = NameTheme::Hearts;
    return true;
  }
  return false;
}

bool buildSpecialName(std::string_view keyText, NameTheme theme, SpecialName& out) {
  std::string typed;
  std::string shown;
  typed.reserve(keyText.size());
  shown.reserve(keyText.size());

  for (char c : keyText) {
    unsigned char uc = static_cast<unsigned char>(c);
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
      typed.push_back(static_cast<char>(std::tolower(uc)));
      shown.push_back(static_cast<char>(std::toupper(uc)));
    } else if (uc >= 32 && uc <= 126) {
      shown.push_back(c);
    }
  }

  std::string_view trimmedShown = trimView(shown);
  if (typed.empty() || trimmedShown.empty()) {
    return false;
  }

  out.typed = std::move(typed);
  out.shown.assign(trimmedShown);
  out.theme = theme;
  return true;
}

}  // namespace

std::vector<SpecialName> defaultSpecialNames() {
  return {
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
}

std::filesystem::path defaultNamesConfigPath() {
  if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr && xdg[0] != '\0') {
    return std::filesystem::path(xdg) / "parade" / "names.toml";
  }
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
    return std::filesystem::path(home) / ".config" / "parade" / "names.toml";
  }
  return {};
}

std::vector<SpecialName> parseSpecialNamesToml(std::string_view content, std::string_view sourceLabel,
                                               std::vector<std::string>* warnings) {
  std::vector<SpecialName> result;
  bool inNamesSection = true;
  std::size_t lineNo = 0;
  std::size_t pos = 0;

  while (pos <= content.size()) {
    std::size_t nl = content.find('\n', pos);
    std::string_view rawLine = (nl == std::string_view::npos) ? content.substr(pos) : content.substr(pos, nl - pos);
    if (!rawLine.empty() && rawLine.back() == '\r') {
      rawLine.remove_suffix(1);
    }
    ++lineNo;

    std::string_view line = trimView(stripInlineComment(rawLine));
    if (!line.empty()) {
      if (line.front() == '[') {
        if (line.size() >= 4 && line.substr(0, 2) == "[[" && line.substr(line.size() - 2) == "]]") {
          inNamesSection = false;
        } else if (line.back() == ']') {
          std::string_view section = trimView(line.substr(1, line.size() - 2));
          inNamesSection = (toLowerAscii(section) == "names");
        } else {
          emitWarning(warnings, formatLineWarning(sourceLabel, lineNo, "malformed section header"));
        }
      } else if (inNamesSection) {
        std::size_t eq = findEqualsOutsideQuotes(line);
        if (eq == std::string_view::npos) {
          emitWarning(warnings, formatLineWarning(sourceLabel, lineNo, "expected 'name = \"theme\"'"));
        } else {
          std::string_view rawKey = line.substr(0, eq);
          std::string_view rawVal = line.substr(eq + 1);
          std::string key;
          std::string val;
          std::string err;

          if (!parseQuotedOrBareToken(rawKey, true, key, err)) {
            emitWarning(warnings, formatLineWarning(sourceLabel, lineNo, "invalid key: " + err));
          } else if (!parseQuotedOrBareToken(rawVal, false, val, err)) {
            emitWarning(warnings, formatLineWarning(sourceLabel, lineNo, "invalid value: " + err));
          } else {
            NameTheme theme = NameTheme::Stars;
            if (!parseTheme(val, theme)) {
              emitWarning(warnings,
                          formatLineWarning(sourceLabel, lineNo,
                                            "unknown theme '" + val + "' (expected \"stars\" or \"hearts\")"));
            } else {
              SpecialName entry;
              if (!buildSpecialName(key, theme, entry)) {
                emitWarning(warnings,
                            formatLineWarning(sourceLabel, lineNo, "name must contain at least one ASCII letter"));
              } else {
                auto it = std::find_if(result.begin(), result.end(),
                                       [&](const SpecialName& existing) { return existing.typed == entry.typed; });
                if (it != result.end()) {
                  it->shown = std::move(entry.shown);
                  it->theme = entry.theme;
                } else {
                  result.push_back(std::move(entry));
                }
              }
            }
          }
        }
      }
    }

    if (nl == std::string_view::npos) break;
    pos = nl + 1;
  }

  return result;
}

std::vector<SpecialName> loadSpecialNames(const std::string& explicitPath, std::vector<std::string>* warnings) {
  std::filesystem::path target;
  bool isExplicit = !explicitPath.empty();

  if (isExplicit) {
    target = explicitPath;
  } else {
    target = defaultNamesConfigPath();
    if (target.empty()) {
      return defaultSpecialNames();
    }
    std::error_code ec;
    if (!std::filesystem::exists(target, ec)) {
      return defaultSpecialNames();
    }
  }

  std::ifstream in(target, std::ios::binary);
  if (!in.is_open()) {
    emitWarning(warnings, "could not read names config '" + target.string() + "', using built-in defaults");
    return defaultSpecialNames();
  }

  std::ostringstream ss;
  ss << in.rdbuf();
  if (in.bad()) {
    emitWarning(warnings, "error reading names config '" + target.string() + "', using built-in defaults");
    return defaultSpecialNames();
  }

  return parseSpecialNamesToml(ss.str(), target.string(), warnings);
}

NameMatcher::NameMatcher(std::vector<SpecialName> names) : names_(std::move(names)) {
  std::stable_sort(names_.begin(), names_.end(),
                   [](const SpecialName& a, const SpecialName& b) { return a.typed.size() > b.typed.size(); });
  maxKeep_ = 16;
  for (const SpecialName& entry : names_) {
    maxKeep_ = std::max(maxKeep_, entry.typed.size());
  }
}

const SpecialName* NameMatcher::feed(int codepoint) {
  if (codepoint >= 'A' && codepoint <= 'Z') codepoint = codepoint - 'A' + 'a';
  if (codepoint < 'a' || codepoint > 'z') return nullptr;
  if (names_.empty()) return nullptr;

  typed_.push_back(static_cast<char>(codepoint));
  if (typed_.size() > maxKeep_) {
    typed_.erase(0, typed_.size() - maxKeep_);
  }

  for (const SpecialName& entry : names_) {
    if (entry.typed.empty()) continue;
    if (typed_.size() >= entry.typed.size() &&
        typed_.compare(typed_.size() - entry.typed.size(), entry.typed.size(), entry.typed) == 0) {
      typed_.clear();
      return &entry;
    }
  }
  return nullptr;
}
