#include "device_watch.hpp"

#include <cstdio>
#include <string>
#include <vector>

#include "i18n.hpp"

namespace {

CFDictionaryRef matching_dict(uint32_t vendor_id, uint32_t product_id) {
  CFNumberRef vendor =
      CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &vendor_id);
  CFNumberRef product =
      CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &product_id);
  const void* keys[] = {CFSTR(kIOHIDVendorIDKey), CFSTR(kIOHIDProductIDKey)};
  const void* values[] = {vendor, product};
  CFDictionaryRef dict = CFDictionaryCreate(
      kCFAllocatorDefault, keys, values, 2, &kCFTypeDictionaryKeyCallBacks,
      &kCFTypeDictionaryValueCallBacks);
  CFRelease(vendor);
  CFRelease(product);
  return dict;
}

int32_t number_property(IOHIDDeviceRef device, CFStringRef key) {
  int32_t value = 0;
  CFTypeRef ref = IOHIDDeviceGetProperty(device, key);
  if (ref && CFGetTypeID(ref) == CFNumberGetTypeID())
    CFNumberGetValue(static_cast<CFNumberRef>(ref), kCFNumberSInt32Type,
                     &value);
  return value;
}

}  // namespace

DeviceWatch::DeviceWatch(uint32_t vendor_id, uint32_t product_id) {
  manager_ = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
  CFDictionaryRef dict = matching_dict(vendor_id, product_id);
  IOHIDManagerSetDeviceMatching(manager_, dict);
  CFRelease(dict);
}

DeviceWatch::~DeviceWatch() {
  if (manager_) {
    IOHIDManagerUnscheduleFromRunLoop(manager_, CFRunLoopGetMain(),
                                      kCFRunLoopDefaultMode);
    CFRelease(manager_);
  }
}

bool DeviceWatch::start() {
  IOHIDManagerRegisterDeviceMatchingCallback(manager_, device_matched, this);
  IOHIDManagerRegisterDeviceRemovalCallback(manager_, device_removed, this);
  IOHIDManagerScheduleWithRunLoop(manager_, CFRunLoopGetMain(),
                                  kCFRunLoopDefaultMode);
  return true;
}

void DeviceWatch::device_matched(void* context, IOReturn, void*,
                                 IOHIDDeviceRef) {
  static_cast<DeviceWatch*>(context)->count_.fetch_add(1);
}

void DeviceWatch::device_removed(void* context, IOReturn, void*,
                                 IOHIDDeviceRef) {
  static_cast<DeviceWatch*>(context)->count_.fetch_sub(1);
}

void DeviceWatch::list_pointing_devices() {
  IOHIDManagerRef manager =
      IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
  IOHIDManagerSetDeviceMatching(manager, nullptr);  // all devices
  CFSetRef devices = IOHIDManagerCopyDevices(manager);
  if (!devices) {
    std::printf("%s\n", i18n::text("devices.none").c_str());
    CFRelease(manager);
    return;
  }
  const CFIndex count = CFSetGetCount(devices);
  std::vector<const void*> refs(count);
  CFSetGetValues(devices, refs.data());
  std::printf("%-6s %-6s  %s\n", "VID", "PID",
              i18n::text("devices.product").c_str());
  for (CFIndex i = 0; i < count; ++i) {
    IOHIDDeviceRef device =
        static_cast<IOHIDDeviceRef>(const_cast<void*>(refs[i]));
    // IOHIDDeviceConformsTo() returns false for everything without the Input
    // Monitoring permission; the primary usage properties remain readable.
    if (number_property(device, CFSTR(kIOHIDPrimaryUsagePageKey)) !=
            kHIDPage_GenericDesktop ||
        number_property(device, CFSTR(kIOHIDPrimaryUsageKey)) !=
            kHIDUsage_GD_Mouse)
      continue;
    std::string name = i18n::text("devices.unnamed");
    char product_name[256];
    CFTypeRef product = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDProductKey));
    if (product && CFGetTypeID(product) == CFStringGetTypeID() &&
        CFStringGetCString(static_cast<CFStringRef>(product), product_name,
                           sizeof(product_name), kCFStringEncodingUTF8))
      name = product_name;
    std::printf("0x%04X 0x%04X  %s\n",
                number_property(device, CFSTR(kIOHIDVendorIDKey)),
                number_property(device, CFSTR(kIOHIDProductIDKey)),
                name.c_str());
  }
  CFRelease(devices);
  CFRelease(manager);
}
