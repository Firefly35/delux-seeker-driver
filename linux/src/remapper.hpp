#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "config.hpp"

// Translation of the mouse's events, independent of evdev and uinput so that
// it builds and is tested on any platform.
struct InputEvent {
  uint16_t type;
  uint16_t code;
  int32_t value;
  bool operator==(const InputEvent&) const = default;
};

// Event to write, and on which virtual device: the pointer clones the mouse,
// the keyboard sends the remapped actions.
struct Output {
  enum class Device { kPointer, kKeyboard };
  Device device;
  InputEvent event;
  bool operator==(const Output&) const = default;
};

class Remapper {
 public:
  explicit Remapper(Config config) : config_(std::move(config)) {}

  void set_config(Config config);

  // Events to emit for one event read from the grabbed mouse. A mapped
  // button press becomes its action on the keyboard (the button itself,
  // press and release, is swallowed); the thumb wheel's mapped direction
  // becomes its action every `wheel_threshold` notches; everything else is
  // forwarded unchanged to the pointer. EV_MSC (scan codes) is dropped.
  std::vector<Output> process(const InputEvent& event);

  // Called for a system action, which Linux cannot perform (macOS-only
  // shortcuts such as Mission Control).
  std::function<void(const Action&)> on_unsupported;

 private:
  void emit_action(const Action& action, std::vector<Output>& out);
  void emit_wheel(int32_t notches, std::vector<Output>& out);

  Config config_;
  int wheel_accumulator_ = 0;  // sign = direction
};
