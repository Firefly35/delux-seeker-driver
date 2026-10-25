#include "config.hpp"

#include <fstream>
#include <sstream>
#include <vector>

namespace {

std::string trim(const std::string& s) {
  const auto begin = s.find_first_not_of(" \t\r");
  if (begin == std::string::npos) return "";
  const auto end = s.find_last_not_of(" \t\r");
  return s.substr(begin, end - begin + 1);
}

[[noreturn]] void fail(int line, Message message) {
  throw ConfigError(std::move(message), line);
}

uint32_t modifier_bit(int line, const std::string& name) {
  if (name == "cmd") return kModCmd;
  if (name == "shift") return kModShift;
  if (name == "alt" || name == "option") return kModAlt;
  if (name == "ctrl") return kModCtrl;
  if (name == "fn") return kModFn;
  fail(line, {"error.unknown_modifier", {name}});
}

MediaKey media_key(int line, const std::string& name) {
  if (name == "play_pause") return MediaKey::kPlayPause;
  if (name == "next") return MediaKey::kNext;
  if (name == "previous") return MediaKey::kPrevious;
  if (name == "volume_up") return MediaKey::kVolumeUp;
  if (name == "volume_down") return MediaKey::kVolumeDown;
  if (name == "mute") return MediaKey::kMute;
  fail(line, {"error.unknown_media_key", {name}});
}

SystemAction system_action(int line, const std::string& name) {
  if (name == "mission_control") return SystemAction::kMissionControl;
  if (name == "app_expose") return SystemAction::kAppExpose;
  if (name == "show_desktop") return SystemAction::kShowDesktop;
  if (name == "spotlight") return SystemAction::kSpotlight;
  if (name == "desktop_left") return SystemAction::kDesktopLeft;
  if (name == "desktop_right") return SystemAction::kDesktopRight;
  fail(line, {"error.unknown_system_action", {name}});
}

Action parse_action(int line, const std::string& spec,
                    const KeyResolver& resolve_key) {
  std::istringstream tokens(spec);
  std::string kind;
  tokens >> kind;

  Action action;
  action.description = spec;

  if (kind == "media") {
    std::string name, extra;
    tokens >> name;
    if (name.empty()) fail(line, {"error.media_without_key", {}});
    if (tokens >> extra) fail(line, {"error.trailing_text", {name}});
    action.type = Action::Type::kMedia;
    action.media_key = media_key(line, name);
    return action;
  }

  if (kind == "system") {
    std::string name, extra;
    tokens >> name;
    if (name.empty()) fail(line, {"error.system_without_action", {}});
    if (tokens >> extra) fail(line, {"error.trailing_text", {name}});
    action.type = Action::Type::kSystem;
    action.system_action = system_action(line, name);
    return action;
  }

  if (kind == "key") {
    std::string combo, extra;
    tokens >> combo;
    if (combo.empty()) fail(line, {"error.key_without_combo", {}});
    if (tokens >> extra) fail(line, {"error.trailing_text", {combo}});

    std::vector<std::string> parts;
    std::string part;
    std::istringstream combo_stream(combo);
    while (std::getline(combo_stream, part, '+')) {
      if (part.empty()) fail(line, {"error.malformed_combo", {combo}});
      parts.push_back(part);
    }
    if (parts.empty()) fail(line, {"error.empty_combo", {}});

    action.type = Action::Type::kKey;
    for (size_t i = 0; i + 1 < parts.size(); ++i)
      action.modifiers |= modifier_bit(line, parts[i]);
    const std::string& key = parts.back();
    const auto code = resolve_key(key);
    if (!code) fail(line, {"error.unresolvable_key", {key}});
    action.keycode = *code;
    return action;
  }

  fail(line, {"error.unknown_action_type", {kind}});
}

// 2=middle, 3=button 4 (rear thumb), 4=button 5 (front thumb).
int64_t button_number(int line, const std::string& name) {
  if (name == "left" || name == "right" || name == "button1" ||
      name == "button2")
    fail(line, {"error.left_right_forbidden", {}});
  if (name == "middle" || name == "button3") return 2;
  if (name.rfind("button", 0) == 0) {
    const std::string digits = name.substr(6);
    if (digits.empty() ||
        digits.find_first_not_of("0123456789") != std::string::npos)
      fail(line, {"error.unknown_button", {name}});
    const long n = std::stol(digits);
    if (n < 3 || n > 32) fail(line, {"error.button_out_of_range", {}});
    return n - 1;  // human buttonN → zero-based CoreGraphics numbering
  }
  fail(line, {"error.unknown_button", {name}});
}

uint32_t parse_uint(int line, const std::string& value) {
  try {
    size_t used = 0;
    const unsigned long n = std::stoul(value, &used, 0);
    if (used != value.size() || n > 0xFFFF) throw std::invalid_argument("");
    return static_cast<uint32_t>(n);
  } catch (const std::exception&) {
    fail(line, {"error.invalid_number", {value}});
  }
}

bool parse_bool(int line, const std::string& value) {
  if (value == "yes" || value == "true") return true;
  if (value == "no" || value == "false") return false;
  fail(line, {"error.invalid_bool", {value}});
}

}  // namespace

Config parse_config(std::istream& input, const KeyResolver& resolve_key) {
  Config config;
  std::string raw_line;
  int line = 0;
  while (std::getline(input, raw_line)) {
    ++line;
    const std::string text = trim(raw_line);
    if (text.empty() || text[0] == '#') continue;

    const auto equals = text.find('=');
    if (equals == std::string::npos)
      fail(line, {"error.missing_equals", {text}});
    const std::string name = trim(text.substr(0, equals));
    const std::string value = trim(text.substr(equals + 1));
    if (name.empty()) fail(line, {"error.empty_directive_name", {}});
    if (value.empty()) fail(line, {"error.empty_value", {name}});

    if (name == "vendor_id") {
      config.vendor_id = parse_uint(line, value);
    } else if (name == "product_id") {
      config.product_id = parse_uint(line, value);
    } else if (name == "require_device") {
      config.require_device = parse_bool(line, value);
    } else if (name == "wheel_threshold") {
      const uint32_t n = parse_uint(line, value);
      if (n < 1 || n > 100) fail(line, {"error.threshold_out_of_range", {}});
      config.wheel_threshold = static_cast<int>(n);
    } else if (name == "wheel_left") {
      if (config.wheel_left) fail(line, {"error.defined_twice", {name}});
      config.wheel_left = parse_action(line, value, resolve_key);
    } else if (name == "wheel_right") {
      if (config.wheel_right) fail(line, {"error.defined_twice", {name}});
      config.wheel_right = parse_action(line, value, resolve_key);
    } else {
      const int64_t button = button_number(line, name);
      if (config.buttons.count(button))
        fail(line, {"error.defined_twice", {name}});
      config.buttons[button] = parse_action(line, value, resolve_key);
    }
  }
  return config;
}

Config load_config(const std::string& path, const KeyResolver& resolve_key) {
  std::ifstream file(path);
  if (!file) throw ConfigError({"error.config_not_found", {path}});
  try {
    return parse_config(file, resolve_key);
  } catch (ConfigError& error) {
    error.path = path;
    throw;
  }
}

std::optional<ConfigError> reload_config(Config& current,
                                         const std::string& path,
                                         const KeyResolver& resolve_key) {
  try {
    current = load_config(path, resolve_key);
    return std::nullopt;
  } catch (const ConfigError& error) {
    return error;
  }
}
