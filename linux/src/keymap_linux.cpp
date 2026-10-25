#include "keymap_linux.hpp"

#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

#include "codes.hpp"

namespace keymap {

namespace {

// Character produced by each key without modifier (ASCII only: accented or
// dead keys are not reachable through a one-character config name).
const std::map<char, uint32_t>& us_layout() {
  static const std::map<char, uint32_t> keys = {
      {'1', 2},   {'2', 3},   {'3', 4},   {'4', 5},   {'5', 6},   {'6', 7},
      {'7', 8},   {'8', 9},   {'9', 10},  {'0', 11},  {'-', 12},  {'=', 13},
      {'q', 16},  {'w', 17},  {'e', 18},  {'r', 19},  {'t', 20},  {'y', 21},
      {'u', 22},  {'i', 23},  {'o', 24},  {'p', 25},  {'[', 26},  {']', 27},
      {'a', 30},  {'s', 31},  {'d', 32},  {'f', 33},  {'g', 34},  {'h', 35},
      {'j', 36},  {'k', 37},  {'l', 38},  {';', 39},  {'\'', 40}, {'`', 41},
      {'\\', 43}, {'z', 44},  {'x', 45},  {'c', 46},  {'v', 47},  {'b', 48},
      {'n', 49},  {'m', 50},  {',', 51},  {'.', 52},  {'/', 53},
  };
  return keys;
}

// French AZERTY (layout "fr").
const std::map<char, uint32_t>& fr_layout() {
  static const std::map<char, uint32_t> keys = {
      {'&', 2},   {'"', 4},   {'\'', 5},  {'(', 6},   {'-', 7},   {'_', 9},
      {')', 12},  {'=', 13},  {'a', 16},  {'z', 17},  {'e', 18},  {'r', 19},
      {'t', 20},  {'y', 21},  {'u', 22},  {'i', 23},  {'o', 24},  {'p', 25},
      {'$', 27},  {'q', 30},  {'s', 31},  {'d', 32},  {'f', 33},  {'g', 34},
      {'h', 35},  {'j', 36},  {'k', 37},  {'l', 38},  {'m', 39},  {'*', 43},
      {'w', 44},  {'x', 45},  {'c', 46},  {'v', 47},  {'b', 48},  {'n', 49},
      {',', 50},  {';', 51},  {':', 52},  {'!', 53},  {'<', 86},
  };
  return keys;
}

const std::map<char, uint32_t>* layout_table(const std::string& layout) {
  if (layout == "us") return &us_layout();
  if (layout == "fr") return &fr_layout();
  return nullptr;
}

std::string first_of_list(std::string value) {
  value = value.substr(0, value.find(','));
  while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
    value.pop_back();
  return value;
}

}  // namespace

std::optional<uint32_t> named_key(const std::string& name) {
  using namespace codes;
  static const std::map<std::string, uint32_t> keys = {
      {"left", kKeyLeft},     {"right", kKeyRight},
      {"up", kKeyUp},         {"down", kKeyDown},
      {"space", kKeySpace},   {"return", kKeyEnter},
      {"enter", kKeyEnter},   {"tab", kKeyTab},
      {"escape", kKeyEsc},    {"backspace", kKeyBackspace},
      {"forward_delete", kKeyDelete},
      {"home", kKeyHome},     {"end", kKeyEnd},
      {"page_up", kKeyPageUp}, {"page_down", kKeyPageDown},
  };
  if (const auto it = keys.find(name); it != keys.end()) return it->second;
  // f1…f20: F1–F10, F11–F12 and F13–F20 are three separate ranges.
  if (name.size() >= 2 && name[0] == 'f' &&
      name.find_first_not_of("0123456789", 1) == std::string::npos) {
    const int n = std::stoi(name.substr(1));
    if (n >= 1 && n <= 10) return kKeyF1 + (n - 1);
    if (n == 11) return kKeyF11;
    if (n == 12) return kKeyF12;
    if (n >= 13 && n <= 20) return kKeyF13 + (n - 13);
  }
  return std::nullopt;
}

std::optional<uint32_t> char_key(char c, const std::string& layout) {
  const auto* table = layout_table(layout);
  if (!table) return std::nullopt;
  if (const auto it = table->find(c); it != table->end()) return it->second;
  return std::nullopt;
}

std::optional<uint32_t> resolve(const std::string& name, const std::string& layout) {
  if (const auto code = named_key(name)) return code;
  if (name.size() == 1) return char_key(name[0], layout);
  return std::nullopt;
}

bool is_supported_layout(const std::string& layout) {
  return layout_table(layout) != nullptr;
}

std::string layout_from(const char* seekerd_env, const char* xkb_env,
                        const std::string& default_keyboard) {
  if (seekerd_env && *seekerd_env) return first_of_list(seekerd_env);
  if (xkb_env && *xkb_env) return first_of_list(xkb_env);
  std::istringstream lines(default_keyboard);
  std::string line;
  while (std::getline(lines, line)) {
    const auto start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line.compare(start, 10, "XKBLAYOUT=") != 0)
      continue;
    std::string value = line.substr(start + 10);
    if (!value.empty() && (value.front() == '"' || value.front() == '\''))
      value = value.substr(1, value.find(value.front(), 1) - 1);
    return first_of_list(value);
  }
  return "";
}

std::string system_layout() {
  std::ifstream file("/etc/default/keyboard");
  std::stringstream content;
  content << file.rdbuf();
  return layout_from(std::getenv("SEEKERD_KEYBOARD_LAYOUT"),
                     std::getenv("XKB_DEFAULT_LAYOUT"), content.str());
}

}  // namespace keymap
