// Key → keycode resolution tests. Character resolution depends on the ACTIVE
// keyboard layout: the round-trip test checks that the returned keycode
// really produces the requested character, whatever the layout (AZERTY
// included). If the TIS API is unavailable (non-graphical session), the test
// FAILS: a silently skipped test is worthless.

#include <Carbon/Carbon.h>

#include <cstdio>

#include "../src/keymap.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

char forward_translate(CGKeyCode code) {
  TISInputSourceRef source = TISCopyCurrentKeyboardLayoutInputSource();
  if (!source) return '\0';
  CFDataRef data = static_cast<CFDataRef>(
      TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData));
  if (!data) {
    CFRelease(source);
    return '\0';
  }
  const UCKeyboardLayout* layout =
      reinterpret_cast<const UCKeyboardLayout*>(CFDataGetBytePtr(data));
  UInt32 dead_key_state = 0;
  UniChar chars[4];
  UniCharCount length = 0;
  const OSStatus status = UCKeyTranslate(
      layout, code, kUCKeyActionDisplay, 0, LMGetKbdType(),
      kUCKeyTranslateNoDeadKeysBit, &dead_key_state, 4, &length, chars);
  CFRelease(source);
  if (status != noErr || length != 1) return '\0';
  return static_cast<char>(chars[0]);
}

}  // namespace

int main() {
  // Named keys: documented kVK_* values, independent of the layout.
  CHECK(keymap::named_key("space") == CGKeyCode(kVK_Space));
  CHECK(keymap::named_key("left") == CGKeyCode(kVK_LeftArrow));
  CHECK(keymap::named_key("f12") == CGKeyCode(kVK_F12));
  CHECK(!keymap::named_key("xyzzy").has_value());

  // Round trip on characters: the resolved keycode must produce the
  // character in the active layout. 'a' and 'q' tell AZERTY from QWERTY: if
  // resolution ignored the layout, one of them would fail on a French
  // keyboard.
  for (const char c : {'a', 'q', 'w', 'z', 'm', '1', '5'}) {
    const auto code = keymap::char_key(c);
    if (!code.has_value()) {
      std::printf("FAIL: character '%c' unresolvable (graphical session "
                  "unavailable?)\n", c);
      ++failures;
      continue;
    }
    CHECK(forward_translate(*code) == c);
  }

  // resolve(): unknown multi-character name rejected, no approximation.
  CHECK(!keymap::resolve("spacebar").has_value());
  CHECK(keymap::resolve("space") == CGKeyCode(kVK_Space));
  CHECK(keymap::resolve("a").has_value());

  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_keymap: OK\n");
  return 0;
}
