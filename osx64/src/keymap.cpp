#include "keymap.hpp"

#include <Carbon/Carbon.h>

#include <unordered_map>

namespace keymap {

std::optional<CGKeyCode> named_key(const std::string& name) {
  static const std::unordered_map<std::string, CGKeyCode> table = {
      {"left", kVK_LeftArrow},
      {"right", kVK_RightArrow},
      {"up", kVK_UpArrow},
      {"down", kVK_DownArrow},
      {"space", kVK_Space},
      {"return", kVK_Return},
      {"enter", kVK_Return},
      {"tab", kVK_Tab},
      {"escape", kVK_Escape},
      {"backspace", kVK_Delete},
      {"forward_delete", kVK_ForwardDelete},
      {"home", kVK_Home},
      {"end", kVK_End},
      {"page_up", kVK_PageUp},
      {"page_down", kVK_PageDown},
      {"f1", kVK_F1},
      {"f2", kVK_F2},
      {"f3", kVK_F3},
      {"f4", kVK_F4},
      {"f5", kVK_F5},
      {"f6", kVK_F6},
      {"f7", kVK_F7},
      {"f8", kVK_F8},
      {"f9", kVK_F9},
      {"f10", kVK_F10},
      {"f11", kVK_F11},
      {"f12", kVK_F12},
      {"f13", kVK_F13},
      {"f14", kVK_F14},
      {"f15", kVK_F15},
      {"f16", kVK_F16},
      {"f17", kVK_F17},
      {"f18", kVK_F18},
      {"f19", kVK_F19},
      {"f20", kVK_F20},
  };
  auto it = table.find(name);
  if (it == table.end()) return std::nullopt;
  return it->second;
}

std::optional<CGKeyCode> char_key(char c) {
  TISInputSourceRef source = TISCopyCurrentKeyboardLayoutInputSource();
  if (!source) return std::nullopt;
  CFDataRef layout_data = static_cast<CFDataRef>(
      TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData));
  if (!layout_data) {
    CFRelease(source);
    return std::nullopt;
  }
  const UCKeyboardLayout* layout =
      reinterpret_cast<const UCKeyboardLayout*>(CFDataGetBytePtr(layout_data));

  std::optional<CGKeyCode> found;
  for (CGKeyCode code = 0; code < 128; ++code) {
    UInt32 dead_key_state = 0;
    UniChar chars[4];
    UniCharCount length = 0;
    OSStatus status = UCKeyTranslate(
        layout, code, kUCKeyActionDisplay, /*modifiers=*/0, LMGetKbdType(),
        kUCKeyTranslateNoDeadKeysBit, &dead_key_state, 4, &length, chars);
    if (status == noErr && length == 1 &&
        chars[0] == static_cast<UniChar>(c)) {
      found = code;
      break;
    }
  }
  CFRelease(source);
  return found;
}

std::optional<CGKeyCode> resolve(const std::string& name) {
  if (auto code = named_key(name)) return code;
  if (name.size() == 1) return char_key(name[0]);
  return std::nullopt;
}

}  // namespace keymap
