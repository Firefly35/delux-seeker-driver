#include "evdev.hpp"

#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>

#include "codes.hpp"

namespace {

constexpr size_t kLongBits = sizeof(unsigned long) * 8;

bool test_bit(const std::vector<unsigned long>& bits, unsigned bit) {
  return (bits[bit / kLongBits] >> (bit % kLongBits)) & 1UL;
}

// Capability bits of one event type (EVIOCGBIT).
std::vector<unsigned long> capability_bits(int fd, unsigned type, unsigned max) {
  std::vector<unsigned long> bits(max / kLongBits + 1, 0);
  ioctl(fd, EVIOCGBIT(type, bits.size() * sizeof(unsigned long)), bits.data());
  return bits;
}

std::optional<InputDeviceInfo> describe(int fd, const std::string& path) {
  InputDeviceInfo info;
  info.path = path;
  input_id id{};
  if (ioctl(fd, EVIOCGID, &id) < 0) return std::nullopt;
  info.vendor = id.vendor;
  info.product = id.product;
  char name[256] = {};
  ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
  info.name = name;
  const auto keys = capability_bits(fd, EV_KEY, KEY_MAX);
  const auto rels = capability_bits(fd, EV_REL, REL_MAX);
  info.is_mouse = test_bit(keys, BTN_LEFT) && test_bit(rels, REL_X);
  return info;
}

}  // namespace

std::vector<InputDeviceInfo> scan_input_devices(std::vector<std::string>* unreadable) {
  std::vector<InputDeviceInfo> devices;
  std::error_code ec;
  for (const auto& entry : std::filesystem::directory_iterator("/dev/input", ec)) {
    const std::string path = entry.path().string();
    if (entry.path().filename().string().rfind("event", 0) != 0) continue;
    const int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
      if (unreadable) unreadable->push_back(path);
      continue;
    }
    if (auto info = describe(fd, path)) devices.push_back(std::move(*info));
    ::close(fd);
  }
  std::sort(devices.begin(), devices.end(),
            [](const auto& a, const auto& b) { return a.path < b.path; });
  return devices;
}

std::optional<GrabbedMouse> GrabbedMouse::open(const InputDeviceInfo& info,
                                               std::string* error) {
  const int fd = ::open(info.path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    if (error) *error = std::strerror(errno);
    return std::nullopt;
  }
  if (ioctl(fd, EVIOCGRAB, 1) < 0) {
    if (error) *error = std::strerror(errno);
    ::close(fd);
    return std::nullopt;
  }
  return GrabbedMouse(fd, info);
}

GrabbedMouse::GrabbedMouse(GrabbedMouse&& other) noexcept
    : fd_(other.fd_), info_(std::move(other.info_)) {
  other.fd_ = -1;
}

GrabbedMouse::~GrabbedMouse() {
  if (fd_ < 0) return;
  ioctl(fd_, EVIOCGRAB, 0);
  ::close(fd_);
}

bool GrabbedMouse::read_events(std::vector<InputEvent>& events) {
  input_event buffer[64];
  for (;;) {
    const ssize_t n = ::read(fd_, buffer, sizeof(buffer));
    if (n < 0) return errno == EAGAIN || errno == EINTR;  // ENODEV: unplugged
    if (n == 0) return false;
    for (ssize_t i = 0; i < n / static_cast<ssize_t>(sizeof(input_event)); ++i)
      events.push_back({buffer[i].type, buffer[i].code, buffer[i].value});
    if (static_cast<size_t>(n) < sizeof(buffer)) return true;
  }
}

std::optional<VirtualDevice> VirtualDevice::create(Kind kind, std::string* error) {
  const int fd = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    if (error) *error = std::string("/dev/uinput: ") + std::strerror(errno);
    return std::nullopt;
  }
  bool ok = ioctl(fd, UI_SET_EVBIT, EV_KEY) >= 0;
  if (kind == Kind::kPointer) {
    for (unsigned button = codes::kBtnLeft; button <= codes::kBtnTask; ++button)
      ok = ok && ioctl(fd, UI_SET_KEYBIT, button) >= 0;
    ok = ok && ioctl(fd, UI_SET_EVBIT, EV_REL) >= 0;
    for (unsigned rel : {REL_X, REL_Y, REL_WHEEL, REL_HWHEEL, REL_WHEEL_HI_RES,
                         REL_HWHEEL_HI_RES})
      ok = ok && ioctl(fd, UI_SET_RELBIT, rel) >= 0;
  } else {
    for (unsigned key = 1; key <= codes::kKeyboardLast; ++key)
      ok = ok && ioctl(fd, UI_SET_KEYBIT, key) >= 0;
  }
  uinput_setup setup{};
  setup.id.bustype = BUS_VIRTUAL;
  std::snprintf(setup.name, UINPUT_MAX_NAME_SIZE, "%s %s", kVirtualDevicePrefix,
                kind == Kind::kPointer ? "pointer" : "keyboard");
  ok = ok && ioctl(fd, UI_DEV_SETUP, &setup) >= 0 && ioctl(fd, UI_DEV_CREATE) >= 0;
  if (!ok) {
    if (error) *error = std::string("uinput: ") + std::strerror(errno);
    ::close(fd);
    return std::nullopt;
  }
  return VirtualDevice(fd);
}

VirtualDevice::VirtualDevice(VirtualDevice&& other) noexcept : fd_(other.fd_) {
  other.fd_ = -1;
}

VirtualDevice& VirtualDevice::operator=(VirtualDevice&& other) noexcept {
  if (this != &other) {
    if (fd_ >= 0) {
      ioctl(fd_, UI_DEV_DESTROY);
      ::close(fd_);
    }
    fd_ = other.fd_;
    other.fd_ = -1;
  }
  return *this;
}

VirtualDevice::~VirtualDevice() {
  if (fd_ < 0) return;
  ioctl(fd_, UI_DEV_DESTROY);
  ::close(fd_);
}

void VirtualDevice::write(const InputEvent& event) {
  input_event ev{};
  ev.type = event.type;
  ev.code = event.code;
  ev.value = event.value;
  // A full kernel queue drops the event, like a real device would.
  [[maybe_unused]] const ssize_t written = ::write(fd_, &ev, sizeof(ev));
}
