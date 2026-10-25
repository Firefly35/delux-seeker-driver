// Linux key resolution. The dangerous failure is silent: with the wrong
// layout, "ctrl+z" (undo) presses the key that types "w" on AZERTY, i.e.
// ctrl+w — close the tab. So the AZERTY table is checked on the letters
// that differ from QWERTY, and the layout detection on its real sources.

#include <cstdio>

#include "codes.hpp"
#include "keymap_linux.hpp"

int main() {
  int failures = 0;
  auto check = [&failures](bool ok, const char* what) {
    if (!ok) {
      std::printf("FAIL: %s\n", what);
      ++failures;
    }
  };
  using keymap::char_key;
  using keymap::named_key;
  using keymap::resolve;

  // Named keys, layout-independent.
  check(named_key("left") == codes::kKeyLeft, "left");
  check(named_key("space") == codes::kKeySpace, "space");
  check(named_key("f1") == codes::kKeyF1, "f1");
  check(named_key("f10") == codes::kKeyF10, "f10");
  check(named_key("f11") == codes::kKeyF11, "f11");
  check(named_key("f12") == codes::kKeyF12, "f12");
  check(named_key("f13") == codes::kKeyF13, "f13");
  check(named_key("f20") == codes::kKeyF20, "f20");
  check(!named_key("f21") && !named_key("f0") && !named_key("spacebar"), "unknown names");

  // QWERTY and AZERTY: same physical keys for the letters that do not move,
  // swapped ones for those that do (evdev: KEY_Q=16, KEY_W=17, KEY_A=30,
  // KEY_Z=44, KEY_SEMICOLON=39, KEY_M=50).
  check(char_key('c', "us") == 46u && char_key('c', "fr") == 46u, "c everywhere");
  check(char_key('a', "us") == 30u && char_key('a', "fr") == 16u, "a");
  check(char_key('q', "us") == 16u && char_key('q', "fr") == 30u, "q");
  check(char_key('z', "us") == 44u && char_key('z', "fr") == 17u, "z");
  check(char_key('w', "us") == 17u && char_key('w', "fr") == 44u, "w");
  check(char_key('m', "us") == 50u && char_key('m', "fr") == 39u, "m");
  check(char_key('1', "us") == 2u && !char_key('1', "fr"), "1 needs shift on AZERTY");
  check(!char_key('a', "de"), "unsupported layout");
  check(resolve("f5", "de") == codes::kKeyF1 + 4, "named keys ignore the layout");
  check(keymap::is_supported_layout("fr") && !keymap::is_supported_layout("de"),
        "supported layouts");

  // Layout detection: SEEKERD_KEYBOARD_LAYOUT, XKB_DEFAULT_LAYOUT, then
  // /etc/default/keyboard; first of a comma list.
  const std::string debian = "XKBMODEL=\"pc105\"\nXKBLAYOUT=\"fr,us\"\nXKBVARIANT=\"\"\n";
  check(keymap::layout_from(nullptr, nullptr, debian) == "fr", "Debian file");
  check(keymap::layout_from(nullptr, "us", debian) == "us", "XKB_DEFAULT_LAYOUT first");
  check(keymap::layout_from("fr", "us", debian) == "fr", "SEEKERD first");
  check(keymap::layout_from(nullptr, nullptr, "  XKBLAYOUT=de\n") == "de", "unquoted");
  check(keymap::layout_from(nullptr, nullptr, "XKBMODEL=pc105\n").empty(), "none");

  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_keymap_linux: OK\n");
  return 0;
}
