#pragma once

#include <cstdint>
#include <functional>
#include <istream>
#include <map>
#include <optional>
#include <string>

#include "message.hpp"

// Platform-neutral config: each host maps these values to its own codes.

enum class MediaKey { kPlayPause, kNext, kPrevious, kVolumeUp, kVolumeDown, kMute };

enum class SystemAction {
  kMissionControl,
  kAppExpose,
  kShowDesktop,
  kSpotlight,
  kDesktopLeft,
  kDesktopRight,
};

// Modifier bits of a key action.
enum Modifier : uint32_t {
  kModCmd = 1u << 0,
  kModShift = 1u << 1,
  kModAlt = 1u << 2,
  kModCtrl = 1u << 3,
  kModFn = 1u << 4,
};

struct Action {
  enum class Type { kKey, kMedia, kSystem };
  Type type = Type::kKey;
  uint32_t keycode = 0;          // if kKey: platform code, from the KeyResolver
  uint32_t modifiers = 0;        // if kKey: Modifier bits
  MediaKey media_key{};          // if kMedia
  SystemAction system_action{};  // if kSystem
  std::string description;       // original text, for logs
};

struct Config {
  uint32_t vendor_id = 0x320F;   // SONiX — Delux Seeker M618XSU, wired
  uint32_t product_id = 0x2218;
  bool require_device = true;    // macOS: passthrough when the mouse is absent
  // Zero-based button number (0=left, 1=right, 2=middle, 3=button 4,
  // 4=button 5, as in CoreGraphics; Linux: BTN_MOUSE + number) → action.
  std::map<int64_t, Action> buttons;
  std::optional<Action> wheel_left;
  std::optional<Action> wheel_right;
  int wheel_threshold = 3;       // thumb wheel notches before triggering
};

// Platform code of a key name ("left", "space", "f5", or a single
// character), or nullopt if the platform cannot produce it.
using KeyResolver = std::function<std::optional<uint32_t>(const std::string&)>;

// Any invalid line (unknown button, unknown modifier, unresolvable key,
// missing value) is a fatal error: ConfigError with the line number (and the
// path, for load_config). No entry is ever silently ignored.
Config parse_config(std::istream& input, const KeyResolver& resolve_key);
Config load_config(const std::string& path, const KeyResolver& resolve_key);

// Reloads `path` into `current`. On error, `current` is left untouched and
// the error is returned: a broken config must never lose the current
// mapping.
std::optional<ConfigError> reload_config(Config& current,
                                         const std::string& path,
                                         const KeyResolver& resolve_key);
