#import "actions.hpp"

#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>
#import <CoreGraphics/CoreGraphics.h>

#include <dlfcn.h>
#include <string>

#include "localized.hpp"
#include "macos_codes.hpp"

namespace {

// Real arrow, navigation and F keys carry the fn flag; system shortcuts
// (e.g. Mission Control's ctrl+↑) include it in their combination and do not
// fire without it.
bool hardware_sets_fn(CGKeyCode keycode) {
  switch (keycode) {
    case kVK_LeftArrow: case kVK_RightArrow: case kVK_UpArrow:
    case kVK_DownArrow: case kVK_Home: case kVK_End: case kVK_PageUp:
    case kVK_PageDown: case kVK_ForwardDelete:
    case kVK_F1: case kVK_F2: case kVK_F3: case kVK_F4: case kVK_F5:
    case kVK_F6: case kVK_F7: case kVK_F8: case kVK_F9: case kVK_F10:
    case kVK_F11: case kVK_F12: case kVK_F13: case kVK_F14: case kVK_F15:
    case kVK_F16: case kVK_F17: case kVK_F18: case kVK_F19: case kVK_F20:
      return true;
    default:
      return false;
  }
}

void post_key(CGKeyCode keycode, CGEventFlags flags) {
  if (hardware_sets_fn(keycode)) flags |= kCGEventFlagMaskSecondaryFn;
  CGEventRef down = CGEventCreateKeyboardEvent(nullptr, keycode, true);
  CGEventRef up = CGEventCreateKeyboardEvent(nullptr, keycode, false);
  CGEventSetFlags(down, flags);
  CGEventSetFlags(up, flags);
  CGEventPost(kCGHIDEventTap, down);
  CGEventPost(kCGHIDEventTap, up);
  CFRelease(down);
  CFRelease(up);
}

// Media keys go through an NX_SYSDEFINED event (subtype 8), not through a
// regular keyboard keycode.
void post_media(MediaKey key, bool down) {
  const int key_code = nx_key_type(key);
  const NSInteger data1 = (key_code << 16) | ((down ? 0xA : 0xB) << 8);
  NSEvent* event =
      [NSEvent otherEventWithType:NSEventTypeSystemDefined
                         location:NSZeroPoint
                    modifierFlags:(down ? 0xA00 : 0xB00)
                        timestamp:0
                     windowNumber:0
                          context:nil
                          subtype:8
                            data1:data1
                            data2:-1];
  CGEventPost(kCGHIDEventTap, event.CGEvent);
}

// Private WindowServer (SkyLight) API, resolved at run time: if Apple removes
// it, seekerd reports it instead of failing to start.
using GetHotKeyFn = int (*)(int, unsigned short*, unsigned short*, uint32_t*);
using HotKeyEnabledFn = bool (*)(int);

void post_system(SystemAction action) {
  static const auto get_value = reinterpret_cast<GetHotKeyFn>(
      dlsym(RTLD_DEFAULT, "CGSGetSymbolicHotKeyValue"));
  static const auto is_enabled = reinterpret_cast<HotKeyEnabledFn>(
      dlsym(RTLD_DEFAULT, "CGSIsSymbolicHotKeyEnabled"));
  const int id = hotkey_id(action);
  if (!get_value || !is_enabled) {
    log_line("daemon.hotkey_api_missing", {std::to_string(id)});
    return;
  }
  if (!is_enabled(id)) {
    log_line("daemon.hotkey_disabled", {std::to_string(id)});
    return;
  }
  unsigned short character = 0, keycode = 0;
  uint32_t modifiers = 0;
  if (get_value(id, &character, &keycode, &modifiers) != 0) {
    log_line("daemon.hotkey_unreadable", {std::to_string(id)});
    return;
  }
  post_key(keycode, static_cast<CGEventFlags>(modifiers));
}

}  // namespace

void perform_action(const Action& action) {
  @autoreleasepool {
    switch (action.type) {
      case Action::Type::kKey:
        post_key(static_cast<CGKeyCode>(action.keycode),
                 event_flags(action.modifiers));
        break;
      case Action::Type::kMedia:
        post_media(action.media_key, true);
        post_media(action.media_key, false);
        break;
      case Action::Type::kSystem:
        post_system(action.system_action);
        break;
    }
  }
}
