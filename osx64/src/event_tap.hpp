#pragma once

#include <CoreGraphics/CoreGraphics.h>

#include "config.hpp"
#include "device_watch.hpp"

class EventTap {
 public:
  EventTap(const Config& config, const DeviceWatch& watch, bool verbose);
  ~EventTap();

  EventTap(const EventTap&) = delete;
  EventTap& operator=(const EventTap&) = delete;

  // Fails (false) without the Accessibility permission.
  bool start();

 private:
  static CGEventRef tap_callback(CGEventTapProxy, CGEventType type,
                                 CGEventRef event, void* context);
  CGEventRef handle(CGEventType type, CGEventRef event);
  CGEventRef handle_button(CGEventType type, CGEventRef event);
  CGEventRef handle_scroll(CGEventRef event);

  const Config& config_;
  const DeviceWatch& watch_;
  const bool verbose_;
  CFMachPortRef tap_ = nullptr;
  CFRunLoopSourceRef source_ = nullptr;
  // Thumb wheel notch accumulator; sign = direction.
  int wheel_accumulator_ = 0;
};
