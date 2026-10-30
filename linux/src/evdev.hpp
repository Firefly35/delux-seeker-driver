#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "remapper.hpp"

// evdev and uinput: the Linux-only input/output layer of seekerd.

struct InputDeviceInfo {
  std::string path;   // /dev/input/eventN
  std::string name;
  uint16_t vendor = 0;
  uint16_t product = 0;
  bool is_mouse = false;  // relative pointer with a left button
};

// Every /dev/input/event* that can be opened; `unreadable` gets the others.
std::vector<InputDeviceInfo> scan_input_devices(std::vector<std::string>* unreadable);

// A mouse grabbed for seekerd alone: its events no longer reach the system
// directly, seekerd re-emits them through the virtual devices.
class GrabbedMouse {
 public:
  // nullopt with `error` set when the device cannot be opened or grabbed.
  static std::optional<GrabbedMouse> open(const InputDeviceInfo& info,
                                          std::string* error);
  GrabbedMouse(GrabbedMouse&& other) noexcept;
  GrabbedMouse& operator=(GrabbedMouse&&) = delete;
  GrabbedMouse(const GrabbedMouse&) = delete;
  ~GrabbedMouse();

  int fd() const { return fd_; }
  const InputDeviceInfo& info() const { return info_; }

  // Events available now; false once the device is gone (unplugged).
  bool read_events(std::vector<InputEvent>& events);

 private:
  GrabbedMouse(int fd, InputDeviceInfo info) : fd_(fd), info_(std::move(info)) {}
  int fd_;
  InputDeviceInfo info_;
};

// A uinput device: the virtual pointer (clone of the mouse) or the virtual
// keyboard (remapped actions).
class VirtualDevice {
 public:
  enum class Kind { kPointer, kKeyboard };
  static std::optional<VirtualDevice> create(Kind kind, std::string* error);
  VirtualDevice(VirtualDevice&& other) noexcept;
  VirtualDevice& operator=(VirtualDevice&& other) noexcept;
  VirtualDevice(const VirtualDevice&) = delete;
  ~VirtualDevice();

  void write(const InputEvent& event);

 private:
  explicit VirtualDevice(int fd) : fd_(fd) {}
  int fd_;
};

// Name prefix of the virtual devices, so that seekerd never grabs its own.
inline constexpr const char* kVirtualDevicePrefix = "seekerd virtual";
