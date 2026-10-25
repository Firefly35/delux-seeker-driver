#pragma once

#include <cstdint>
#include <optional>
#include <string>

// Key names of the config → Linux key codes (evdev). Evdev codes are
// physical key positions, so a character depends on the keyboard layout: on
// AZERTY, "z" is the key that QWERTY calls W. Supported layouts: "us" and
// "fr" (AZERTY); named keys and media keys do not depend on the layout.
namespace keymap {

// Layout-independent named key ("left", "space", "f1"...).
std::optional<uint32_t> named_key(const std::string& name);

// Key producing `c` without modifier in `layout`.
std::optional<uint32_t> char_key(char c, const std::string& layout);

// named_key first, then char_key if the name is a single character.
std::optional<uint32_t> resolve(const std::string& name, const std::string& layout);

bool is_supported_layout(const std::string& layout);

// Layout of the system, from the first source that names one:
// SEEKERD_KEYBOARD_LAYOUT, XKB_DEFAULT_LAYOUT, then XKBLAYOUT in
// /etc/default/keyboard (Debian, Ubuntu). The first of a comma list ("fr,us")
// wins; "" if none names a layout.
std::string system_layout();
// Same, from given values (for tests): environment values, then the content
// of /etc/default/keyboard.
std::string layout_from(const char* seekerd_env, const char* xkb_env,
                        const std::string& default_keyboard);

}  // namespace keymap
