#include "event_tap.hpp"

#include <cstdio>
#include <cstdlib>

#include "actions.hpp"
#include "localized.hpp"

EventTap::EventTap(const Config& config, const DeviceWatch& watch, bool verbose)
    : config_(config), watch_(watch), verbose_(verbose) {}

EventTap::~EventTap() {
  if (source_) {
    CFRunLoopRemoveSource(CFRunLoopGetMain(), source_, kCFRunLoopCommonModes);
    CFRelease(source_);
  }
  if (tap_) CFRelease(tap_);
}

bool EventTap::start() {
  const CGEventMask mask = CGEventMaskBit(kCGEventOtherMouseDown) |
                           CGEventMaskBit(kCGEventOtherMouseUp) |
                           CGEventMaskBit(kCGEventScrollWheel);
  tap_ = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap,
                          kCGEventTapOptionDefault, mask, tap_callback, this);
  if (!tap_) return false;
  source_ = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, tap_, 0);
  CFRunLoopAddSource(CFRunLoopGetMain(), source_, kCFRunLoopCommonModes);
  CGEventTapEnable(tap_, true);
  return true;
}

CGEventRef EventTap::tap_callback(CGEventTapProxy, CGEventType type,
                                  CGEventRef event, void* context) {
  return static_cast<EventTap*>(context)->handle(type, event);
}

CGEventRef EventTap::handle(CGEventType type, CGEventRef event) {
  // The system disables a tap it deems too slow: re-enable it, otherwise the
  // remapped buttons silently turn back into ordinary buttons.
  if (type == kCGEventTapDisabledByTimeout ||
      type == kCGEventTapDisabledByUserInput) {
    if (tap_) CGEventTapEnable(tap_, true);
    log_line("daemon.tap_rearmed");
    return event;
  }

  if (config_.require_device && !watch_.present()) return event;

  switch (type) {
    case kCGEventOtherMouseDown:
    case kCGEventOtherMouseUp:
      return handle_button(type, event);
    case kCGEventScrollWheel:
      return handle_scroll(event);
    default:
      return event;
  }
}

CGEventRef EventTap::handle_button(CGEventType type, CGEventRef event) {
  const int64_t button =
      CGEventGetIntegerValueField(event, kCGMouseEventButtonNumber);
  const auto it = config_.buttons.find(button);
  if (verbose_)
    log_line(it != config_.buttons.end() ? "daemon.button_event_remapped"
                                         : "daemon.button_event",
             {std::to_string(button), std::to_string(button + 1),
              type == kCGEventOtherMouseDown ? "down" : "up"});
  if (it == config_.buttons.end()) return event;
  if (type == kCGEventOtherMouseDown) perform_action(it->second);
  return nullptr;  // also swallow the up event, so as not to leave half a click
}

CGEventRef EventTap::handle_scroll(CGEventRef event) {
  if (!config_.wheel_left && !config_.wheel_right) return event;
  // Trackpads produce "continuous" scrolling; the M618XSU thumb wheel sends
  // discrete notches on the horizontal axis.
  if (CGEventGetIntegerValueField(event, kCGScrollWheelEventIsContinuous))
    return event;
  const int64_t delta =
      CGEventGetIntegerValueField(event, kCGScrollWheelEventDeltaAxis2);
  if (delta == 0) return event;  // vertical wheel: left alone

  if (verbose_)
    log_line("daemon.thumb_wheel_event",
             {std::to_string(delta), std::to_string(wheel_accumulator_)});

  // Any change of direction starts over from zero, even through an
  // unmapped direction.
  if ((delta > 0) != (wheel_accumulator_ > 0)) wheel_accumulator_ = 0;

  // delta > 0 = leftward gesture (to be checked once with --verbose).
  const auto& action = delta > 0 ? config_.wheel_left : config_.wheel_right;
  if (!action) return event;  // unmapped direction: passthrough

  wheel_accumulator_ += static_cast<int>(delta);

  if (std::abs(wheel_accumulator_) >= config_.wheel_threshold) {
    wheel_accumulator_ = 0;
    perform_action(*action);
  }
  return nullptr;  // the mapped direction swallows horizontal scrolling
}
