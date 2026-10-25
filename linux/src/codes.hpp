#pragma once

#include <cstdint>

// Linux input event codes used by the portable part of seekerd (remapper,
// key resolution), which must build and be tested without the Linux headers.
// The values are the kernel's stable ABI (linux/input-event-codes.h); when
// those headers are available, every value is checked against them below.
namespace codes {

// Event types and codes.
constexpr uint16_t kEvSyn = 0x00, kEvKey = 0x01, kEvRel = 0x02, kEvMsc = 0x04;
constexpr uint16_t kSynReport = 0;
constexpr uint16_t kRelX = 0x00, kRelY = 0x01, kRelHWheel = 0x06,
                   kRelWheel = 0x08, kRelWheelHiRes = 0x0b,
                   kRelHWheelHiRes = 0x0c;

// Mouse buttons: BTN_MOUSE + zero-based button number (config.hpp).
constexpr uint16_t kBtnMouse = 0x110, kBtnLeft = 0x110, kBtnTask = 0x117;

// Modifiers.
constexpr uint16_t kKeyLeftCtrl = 29, kKeyLeftShift = 42, kKeyLeftAlt = 56,
                   kKeyLeftMeta = 125;

// Named keys.
constexpr uint16_t kKeyEsc = 1, kKeyBackspace = 14, kKeyTab = 15,
                   kKeyEnter = 28, kKeySpace = 57, kKeyF1 = 59, kKeyF10 = 68,
                   kKeyF11 = 87, kKeyF12 = 88, kKeyHome = 102, kKeyUp = 103,
                   kKeyPageUp = 104, kKeyLeft = 105, kKeyRight = 106,
                   kKeyEnd = 107, kKeyDown = 108, kKeyPageDown = 109,
                   kKeyDelete = 111, kKeyF13 = 183, kKeyF20 = 190;

// Media keys.
constexpr uint16_t kKeyMute = 113, kKeyVolumeDown = 114, kKeyVolumeUp = 115,
                   kKeyNextSong = 163, kKeyPlayPause = 164,
                   kKeyPreviousSong = 165;

// Highest keyboard key the virtual keyboard declares (covers F13–F24 and
// the media keys above).
constexpr uint16_t kKeyboardLast = 248;

}  // namespace codes

#if __has_include(<linux/input-event-codes.h>)
#include <linux/input-event-codes.h>
static_assert(codes::kEvSyn == EV_SYN && codes::kEvKey == EV_KEY &&
              codes::kEvRel == EV_REL && codes::kEvMsc == EV_MSC);
static_assert(codes::kSynReport == SYN_REPORT);
static_assert(codes::kRelX == REL_X && codes::kRelY == REL_Y &&
              codes::kRelHWheel == REL_HWHEEL && codes::kRelWheel == REL_WHEEL &&
              codes::kRelWheelHiRes == REL_WHEEL_HI_RES &&
              codes::kRelHWheelHiRes == REL_HWHEEL_HI_RES);
static_assert(codes::kBtnMouse == BTN_MOUSE && codes::kBtnLeft == BTN_LEFT &&
              codes::kBtnTask == BTN_TASK);
static_assert(codes::kKeyLeftCtrl == KEY_LEFTCTRL &&
              codes::kKeyLeftShift == KEY_LEFTSHIFT &&
              codes::kKeyLeftAlt == KEY_LEFTALT &&
              codes::kKeyLeftMeta == KEY_LEFTMETA);
static_assert(codes::kKeyEsc == KEY_ESC && codes::kKeyBackspace == KEY_BACKSPACE &&
              codes::kKeyTab == KEY_TAB && codes::kKeyEnter == KEY_ENTER &&
              codes::kKeySpace == KEY_SPACE && codes::kKeyF1 == KEY_F1 &&
              codes::kKeyF10 == KEY_F10 && codes::kKeyF11 == KEY_F11 &&
              codes::kKeyF12 == KEY_F12 && codes::kKeyHome == KEY_HOME &&
              codes::kKeyUp == KEY_UP && codes::kKeyPageUp == KEY_PAGEUP &&
              codes::kKeyLeft == KEY_LEFT && codes::kKeyRight == KEY_RIGHT &&
              codes::kKeyEnd == KEY_END && codes::kKeyDown == KEY_DOWN &&
              codes::kKeyPageDown == KEY_PAGEDOWN &&
              codes::kKeyDelete == KEY_DELETE && codes::kKeyF13 == KEY_F13 &&
              codes::kKeyF20 == KEY_F20);
static_assert(codes::kKeyMute == KEY_MUTE &&
              codes::kKeyVolumeDown == KEY_VOLUMEDOWN &&
              codes::kKeyVolumeUp == KEY_VOLUMEUP &&
              codes::kKeyNextSong == KEY_NEXTSONG &&
              codes::kKeyPlayPause == KEY_PLAYPAUSE &&
              codes::kKeyPreviousSong == KEY_PREVIOUSSONG);
#endif
