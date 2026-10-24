#pragma once

#include <IOKit/hid/IOHIDManager.h>

#include <atomic>
#include <cstdint>

// Watches for the mouse (VID/PID) through IOHIDManager. Enumeration and
// arrival/removal notifications do not require opening the devices, hence
// no Input Monitoring permission.
class DeviceWatch {
 public:
  DeviceWatch(uint32_t vendor_id, uint32_t product_id);
  ~DeviceWatch();

  DeviceWatch(const DeviceWatch&) = delete;
  DeviceWatch& operator=(const DeviceWatch&) = delete;

  // Call from the main run loop thread before CFRunLoopRun().
  bool start();
  bool present() const { return count_.load() > 0; }

  // Lists connected HID pointing devices on stdout (helps set VID/PID).
  static void list_pointing_devices();

 private:
  static void device_matched(void* context, IOReturn, void*, IOHIDDeviceRef);
  static void device_removed(void* context, IOReturn, void*, IOHIDDeviceRef);

  IOHIDManagerRef manager_ = nullptr;
  std::atomic<int> count_{0};
};
