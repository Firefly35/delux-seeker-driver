#pragma once

#include <CoreGraphics/CoreGraphics.h>

#include <optional>
#include <string>

namespace keymap {

// Layout-independent named key ("left", "space", "f1"...).
std::optional<CGKeyCode> named_key(const std::string& name);

// Resolves a character to the keycode that produces it in the ACTIVE
// keyboard layout (AZERTY included). Fails outside a graphical session.
std::optional<CGKeyCode> char_key(char c);

// named_key first, then char_key if the name is a single character.
std::optional<CGKeyCode> resolve(const std::string& name);

// resolve() as the KeyResolver of the config parser (config.hpp).
inline std::optional<uint32_t> resolve_code(const std::string& name) {
  if (const auto code = resolve(name)) return *code;
  return std::nullopt;
}

}  // namespace keymap
