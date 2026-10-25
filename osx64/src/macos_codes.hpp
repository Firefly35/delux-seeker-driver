#pragma once

#include <CoreGraphics/CoreGraphics.h>
#include <IOKit/hidsystem/ev_keymap.h>

#include "config.hpp"

// macOS codes of the platform-neutral config values (config.hpp).

inline CGEventFlags event_flags(uint32_t modifiers) {
  CGEventFlags flags = 0;
  if (modifiers & kModCmd) flags |= kCGEventFlagMaskCommand;
  if (modifiers & kModShift) flags |= kCGEventFlagMaskShift;
  if (modifiers & kModAlt) flags |= kCGEventFlagMaskAlternate;
  if (modifiers & kModCtrl) flags |= kCGEventFlagMaskControl;
  if (modifiers & kModFn) flags |= kCGEventFlagMaskSecondaryFn;
  return flags;
}

// NX_KEYTYPE_* of a media key, sent as an NX_SYSDEFINED event.
inline int nx_key_type(MediaKey key) {
  switch (key) {
    case MediaKey::kPlayPause: return NX_KEYTYPE_PLAY;
    case MediaKey::kNext: return NX_KEYTYPE_NEXT;
    case MediaKey::kPrevious: return NX_KEYTYPE_PREVIOUS;
    case MediaKey::kVolumeUp: return NX_KEYTYPE_SOUND_UP;
    case MediaKey::kVolumeDown: return NX_KEYTYPE_SOUND_DOWN;
    case MediaKey::kMute: return NX_KEYTYPE_MUTE;
  }
  return NX_KEYTYPE_PLAY;
}

// WindowServer "symbolic hotkey" identifier of a system action.
inline int hotkey_id(SystemAction action) {
  switch (action) {
    case SystemAction::kMissionControl: return 32;
    case SystemAction::kAppExpose: return 33;
    case SystemAction::kShowDesktop: return 36;
    case SystemAction::kSpotlight: return 64;
    case SystemAction::kDesktopLeft: return 79;
    case SystemAction::kDesktopRight: return 81;
  }
  return 0;
}
