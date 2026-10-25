// The macOS codes of the neutral config values. Before the core became
// portable, the parser produced these codes itself and test_config checked
// them; this test keeps that mapping covered (a "cmd" sending Control would
// otherwise pass every other test).

#include <cstdio>

#include "macos_codes.hpp"

int main() {
  int failures = 0;
  auto check = [&failures](bool ok, const char* what) {
    if (!ok) {
      std::printf("FAIL: %s\n", what);
      ++failures;
    }
  };
  check(event_flags(kModCmd) == kCGEventFlagMaskCommand, "cmd");
  check(event_flags(kModShift) == kCGEventFlagMaskShift, "shift");
  check(event_flags(kModAlt) == kCGEventFlagMaskAlternate, "alt");
  check(event_flags(kModCtrl) == kCGEventFlagMaskControl, "ctrl");
  check(event_flags(kModFn) == kCGEventFlagMaskSecondaryFn, "fn");
  check(event_flags(kModCmd | kModShift) ==
            (kCGEventFlagMaskCommand | kCGEventFlagMaskShift), "cmd+shift");
  check(event_flags(0) == 0, "no modifier");

  // Values of the former MediaKey/SystemAction enums (NX_KEYTYPE_* and the
  // WindowServer hotkey identifiers measured on macOS 27).
  check(nx_key_type(MediaKey::kVolumeUp) == 0, "volume up");
  check(nx_key_type(MediaKey::kVolumeDown) == 1, "volume down");
  check(nx_key_type(MediaKey::kMute) == 7, "mute");
  check(nx_key_type(MediaKey::kPlayPause) == 16, "play/pause");
  check(nx_key_type(MediaKey::kNext) == 17, "next");
  check(nx_key_type(MediaKey::kPrevious) == 18, "previous");
  check(hotkey_id(SystemAction::kMissionControl) == 32, "Mission Control");
  check(hotkey_id(SystemAction::kAppExpose) == 33, "App Exposé");
  check(hotkey_id(SystemAction::kShowDesktop) == 36, "Show Desktop");
  check(hotkey_id(SystemAction::kSpotlight) == 64, "Spotlight");
  check(hotkey_id(SystemAction::kDesktopLeft) == 79, "desktop left");
  check(hotkey_id(SystemAction::kDesktopRight) == 81, "desktop right");

  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_macos_codes: OK\n");
  return 0;
}
