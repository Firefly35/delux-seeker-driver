#include "i18n.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace {

struct State {
  std::vector<std::string> directories;
  i18n::LanguagesProvider preferred = i18n::posix_languages;
  std::string language;
  std::map<std::string, std::map<std::string, std::string>> catalogs;
};

State& state() {
  static State instance;
  return instance;
}

std::string lowercase(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

// Language tag normalized for comparison: lowercase, '-' as separator.
std::string normalized(std::string tag) {
  std::replace(tag.begin(), tag.end(), '_', '-');
  return lowercase(tag);
}

void append_utf8(std::string& out, uint32_t code) {
  if (code < 0x80) {
    out += static_cast<char>(code);
  } else if (code < 0x800) {
    out += static_cast<char>(0xC0 | (code >> 6));
    out += static_cast<char>(0x80 | (code & 0x3F));
  } else if (code < 0x10000) {
    out += static_cast<char>(0xE0 | (code >> 12));
    out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (code & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (code >> 18));
    out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (code & 0x3F));
  }
}

// Cursor over a .strings file.
class Reader {
 public:
  explicit Reader(const std::string& text) : text_(text) {}

  bool done() {
    skip_blanks();
    return pos_ >= text_.size();
  }
  int line() const { return line_; }

  bool expect(char c) {
    skip_blanks();
    if (pos_ < text_.size() && text_[pos_] == c) {
      ++pos_;
      return true;
    }
    return false;
  }

  // "…" with the escapes of the format: \" \\ \n \t \r \UXXXX (UTF-16).
  bool quoted(std::string& out) {
    skip_blanks();
    if (pos_ >= text_.size() || text_[pos_] != '"') return false;
    ++pos_;
    out.clear();
    uint32_t pending_high = 0;
    while (pos_ < text_.size()) {
      const char c = text_[pos_++];
      if (c == '"') return pending_high == 0;
      if (c == '\n') ++line_;
      if (c != '\\') {
        out += c;
        continue;
      }
      if (pos_ >= text_.size()) return false;
      const char e = text_[pos_++];
      switch (e) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case '"': out += '"'; break;
        case '\\': out += '\\'; break;
        case 'U':
        case 'u': {
          if (pos_ + 4 > text_.size()) return false;
          uint32_t unit = 0;
          for (int k = 0; k < 4; ++k) {
            const char h = text_[pos_++];
            if (!std::isxdigit(static_cast<unsigned char>(h))) return false;
            unit = unit * 16 + static_cast<uint32_t>(
                std::isdigit(static_cast<unsigned char>(h)) ? h - '0'
                                                            : std::tolower(h) - 'a' + 10);
          }
          if (unit >= 0xD800 && unit < 0xDC00) {
            pending_high = unit;
          } else if (unit >= 0xDC00 && unit < 0xE000 && pending_high) {
            append_utf8(out, 0x10000 + ((pending_high - 0xD800) << 10) + (unit - 0xDC00));
            pending_high = 0;
          } else {
            append_utf8(out, unit);
          }
          break;
        }
        default: out += e;  // unknown escape: the character itself
      }
    }
    return false;
  }

 private:
  void skip_blanks() {
    while (pos_ < text_.size()) {
      const char c = text_[pos_];
      if (c == '\n') {
        ++line_;
        ++pos_;
      } else if (std::isspace(static_cast<unsigned char>(c))) {
        ++pos_;
      } else if (text_.compare(pos_, 2, "/*") == 0) {
        const auto end = text_.find("*/", pos_ + 2);
        const auto stop = end == std::string::npos ? text_.size() : end + 2;
        line_ += static_cast<int>(std::count(text_.begin() + pos_, text_.begin() + stop, '\n'));
        pos_ = stop;
      } else if (text_.compare(pos_, 2, "//") == 0) {
        while (pos_ < text_.size() && text_[pos_] != '\n') ++pos_;
      } else {
        return;
      }
    }
  }

  const std::string& text_;
  size_t pos_ = 0;
  int line_ = 1;
};

std::map<std::string, std::string> load_catalog(const std::string& language) {
  std::map<std::string, std::string> entries;
  for (const auto& directory : state().directories) {
    const fs::path lproj = fs::path(directory) / (language + ".lproj");
    std::error_code ec;
    if (!fs::is_directory(lproj, ec)) continue;
    std::vector<fs::path> tables;
    for (const auto& entry : fs::directory_iterator(lproj, ec))
      if (entry.path().extension() == ".strings") tables.push_back(entry.path());
    std::sort(tables.begin(), tables.end());
    for (const auto& table : tables) {
      std::ifstream file(table, std::ios::binary);
      std::ostringstream content;
      content << file.rdbuf();
      std::string error;
      for (auto& [key, value] : i18n::parse_strings(content.str(), &error))
        entries[key] = std::move(value);
      if (!error.empty())
        std::fprintf(stderr, "seekerd: unreadable catalog %s: %s\n",
                     table.string().c_str(), error.c_str());
    }
  }
  return entries;
}

const std::map<std::string, std::string>& cached_catalog(
    const std::string& language) {
  auto& catalogs = state().catalogs;
  auto it = catalogs.find(language);
  if (it == catalogs.end())
    it = catalogs.emplace(language, load_catalog(language)).first;
  return it->second;
}

std::string substitute(const std::string& format,
                       const std::vector<std::string>& args) {
  std::string out;
  for (size_t i = 0; i < format.size(); ++i) {
    if (format[i] != '%') {
      out += format[i];
      continue;
    }
    if (i + 1 < format.size() && format[i + 1] == '%') {
      out += '%';
      ++i;
      continue;
    }
    // %N$@ : positional argument N (1-based).
    size_t j = i + 1, n = 0;
    while (j < format.size() && std::isdigit(static_cast<unsigned char>(format[j])))
      n = n * 10 + (format[j++] - '0');
    if (n > 0 && j + 1 < format.size() && format[j] == '$' &&
        format[j + 1] == '@' && n <= args.size()) {
      out += args[n - 1];
      i = j + 1;
      continue;
    }
    out += '%';
  }
  return out;
}

}  // namespace

namespace i18n {

void set_directories(std::vector<std::string> directories) {
  state().directories = std::move(directories);
  state().catalogs.clear();
}

const std::vector<std::string>& directories() { return state().directories; }

void set_preferred_languages(LanguagesProvider provider) {
  state().preferred = std::move(provider);
}

void set_language(const std::string& language) { state().language = language; }

std::string language() {
  if (state().language.empty()) {
    const auto available = available_languages();
    std::string chosen;
    if (const char* forced = std::getenv("SEEKERD_LANG"))
      chosen = match_language({forced}, available);
    if (chosen.empty() && state().preferred)
      chosen = match_language(state().preferred(), available);
    state().language = chosen.empty() ? "en" : chosen;
  }
  return state().language;
}

std::vector<std::string> available_languages() {
  std::set<std::string> languages;
  for (const auto& directory : state().directories) {
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(directory, ec))
      if (entry.is_directory() && entry.path().extension() == ".lproj")
        languages.insert(entry.path().stem().string());
  }
  return {languages.begin(), languages.end()};
}

std::map<std::string, std::string> catalog(const std::string& language) {
  return cached_catalog(language);
}

std::string text(const std::string& key, const std::vector<std::string>& args) {
  for (const std::string& language : {i18n::language(), std::string("en")}) {
    const auto& entries = cached_catalog(language);
    const auto it = entries.find(key);
    if (it != entries.end()) return substitute(it->second, args);
  }
  // No translation at all: keep the arguments readable after the key.
  std::string fallback = key;
  for (size_t i = 0; i < args.size(); ++i)
    fallback += (i == 0 ? ": " : ", ") + args[i];
  return fallback;
}

std::map<std::string, std::string> parse_strings(const std::string& content,
                                                 std::string* error) {
  std::map<std::string, std::string> entries;
  Reader reader(content);
  while (!reader.done()) {
    std::string key, value;
    const int line = reader.line();
    if (!reader.quoted(key) || !reader.expect('=') || !reader.quoted(value) ||
        !reader.expect(';')) {
      if (error) *error = "syntax error at line " + std::to_string(line);
      return entries;
    }
    entries[key] = value;
  }
  return entries;
}

std::string match_language(const std::vector<std::string>& preferred,
                           const std::vector<std::string>& available) {
  for (const auto& tag : preferred) {
    const std::string wanted = normalized(tag);
    for (const auto& language : available)
      if (normalized(language) == wanted) return language;
    const std::string base = wanted.substr(0, wanted.find('-'));
    for (const auto& language : available)
      if (normalized(language) == base) return language;
  }
  return "";
}

std::vector<std::string> posix_languages() {
  std::vector<std::string> tags;
  auto add = [&tags](std::string value) {
    value = value.substr(0, value.find('.'));  // drop the encoding
    value = value.substr(0, value.find('@'));  // and the modifier
    if (!value.empty() && value != "C" && value != "POSIX") tags.push_back(value);
  };
  if (const char* list = std::getenv("LANGUAGE")) {
    std::istringstream entries(list);
    std::string entry;
    while (std::getline(entries, entry, ':')) add(entry);
  }
  for (const char* name : {"LC_ALL", "LC_MESSAGES", "LANG"})
    if (const char* value = std::getenv(name); value && *value) {
      add(value);
      break;
    }
  return tags;
}

}  // namespace i18n
