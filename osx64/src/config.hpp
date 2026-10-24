#pragma once

#include <CoreGraphics/CoreGraphics.h>

#include <cstdint>
#include <istream>
#include <map>
#include <optional>
#include <string>

#include "message.hpp"

// Media keys (NX_KEYTYPE_* constants from IOKit/hidsystem/ev_keymap.h).
enum class MediaKey : int {
  kVolumeUp = 0,
  kVolumeDown = 1,
  kMute = 7,
  kPlayPause = 16,
  kNext = 17,
  kPrevious = 18,
};

// macOS system shortcuts; the value is the WindowServer "symbolic hotkey"
// identifier, whose configured combination seekerd replays.
enum class SystemAction : int {
  kMissionControl = 32,
  kAppExpose = 33,
  kShowDesktop = 36,
  kSpotlight = 64,
  kDesktopLeft = 79,
  kDesktopRight = 81,
};

struct Action {
  enum class Type { kKey, kMedia, kSystem };
  Type type = Type::kKey;
  CGKeyCode keycode = 0;      // if kKey
  CGEventFlags flags = 0;     // if kKey
  MediaKey media_key{};       // if kMedia
  SystemAction system_action{};  // if kSystem
  std::string description;    // original text, for logs
};

struct Config {
  uint32_t vendor_id = 0x320F;   // SONiX — Delux Seeker M618XSU, wired
  uint32_t product_id = 0x2218;
  bool require_device = true;    // passthrough when the mouse is absent
  // CoreGraphics button number (2=middle, 3=button 4, 4=button 5) → action.
  std::map<int64_t, Action> buttons;
  std::optional<Action> wheel_left;
  std::optional<Action> wheel_right;
  int wheel_threshold = 3;       // thumb wheel notches before triggering
};

// Any invalid line (unknown button, unknown modifier, unresolvable key,
// missing value) is a fatal error: ConfigError with the line number (and the
// path, for load_config). No entry is ever silently ignored.
Config parse_config(std::istream& input);
Config load_config(const std::string& path);

// Reloads `path` into `current`. On error, `current` is left untouched and
// the error message is returned: a broken config must never lose the
// current mapping.
std::optional<ConfigError> reload_config(Config& current,
                                         const std::string& path);
