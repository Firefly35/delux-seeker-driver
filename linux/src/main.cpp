#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <sys/inotify.h>
#include <sys/signalfd.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "codes.hpp"
#include "config.hpp"
#include "evdev.hpp"
#include "i18n.hpp"
#include "keymap_linux.hpp"
#include "localized.hpp"
#include "remapper.hpp"

namespace fs = std::filesystem;

namespace {

std::string default_config_path() {
  const char* home = std::getenv("HOME");
  return std::string(home ? home : "") + "/.config/seekerd.conf";
}

// Catalogs next to the executable (build tree), then installed ones.
void init_i18n_linux() {
  std::error_code ec;
  const fs::path exe = fs::read_symlink("/proc/self/exe", ec);
  const fs::path dir = exe.parent_path();
  for (const fs::path& candidate :
       {dir / "locales", dir / ".." / "share" / "seekerd" / "locales"}) {
    if (fs::is_directory(candidate / "en.lproj", ec)) {
      i18n::set_directories({fs::weakly_canonical(candidate, ec).string()});
      return;
    }
  }
  std::fprintf(stderr, "seekerd: localization catalogs not found, messages "
                       "are shown as keys\n");
}

std::string hex_id(uint16_t vendor, uint16_t product) {
  char text[16];
  std::snprintf(text, sizeof(text), "0x%04X:0x%04X", vendor, product);
  return text;
}

void list_devices() {
  std::vector<std::string> unreadable;
  const auto devices = scan_input_devices(&unreadable);
  bool any = false;
  std::printf("%-6s %-6s  %-20s %s\n", "VID", "PID", "", i18n::text("devices.product").c_str());
  for (const auto& device : devices) {
    if (!device.is_mouse) continue;
    any = true;
    std::printf("0x%04X 0x%04X  %-20s %s\n", device.vendor, device.product,
                device.path.c_str(),
                device.name.empty() ? i18n::text("devices.unnamed").c_str()
                                    : device.name.c_str());
  }
  if (!any) std::printf("%s\n", i18n::text("devices.none").c_str());
  if (!unreadable.empty())
    log_line("devices.unreadable", {std::to_string(unreadable.size())});
}

void log_summary(const Config& config, const std::string& layout) {
  const char* wheel = config.wheel_left && config.wheel_right ? "daemon.wheel.both"
                      : config.wheel_left                     ? "daemon.wheel.left"
                      : config.wheel_right                    ? "daemon.wheel.right"
                                                              : "daemon.wheel.none";
  log_line("daemon.active", {hex_id(config.vendor_id, config.product_id),
                             std::to_string(config.buttons.size()),
                             i18n::text(wheel), layout});
}

// System actions are macOS shortcuts: say so at load rather than at use.
void warn_unsupported(const Config& config) {
  auto check = [](const Action& action) {
    if (action.type == Action::Type::kSystem)
      log_line("daemon.system_unsupported", {action.description});
  };
  for (const auto& [button, action] : config.buttons) check(action);
  if (config.wheel_left) check(*config.wheel_left);
  if (config.wheel_right) check(*config.wheel_right);
}

class Daemon {
 public:
  Daemon(std::string config_path, std::string layout, bool verbose)
      : config_path_(std::move(config_path)),
        layout_(std::move(layout)),
        verbose_(verbose),
        remapper_(Config{}) {}

  int run();

 private:
  KeyResolver resolver() const {
    return [layout = layout_](const std::string& name) {
      return keymap::resolve(name, layout);
    };
  }
  void load();
  void reload();
  void grab_new_devices();
  void handle(GrabbedMouse& mouse, const InputEvent& event);

  std::string config_path_;
  std::string layout_;
  bool verbose_;
  Config config_;
  Remapper remapper_;
  std::optional<VirtualDevice> pointer_, keyboard_;
  std::map<std::string, GrabbedMouse> mice_;  // by device path
  std::map<std::string, std::string> refused_;  // path → last error logged
};

// Started at login by systemd, seekerd must not exit for a missing or
// invalid config: it runs without any mapping until the config is fixed.
void Daemon::load() {
  try {
    config_ = load_config(config_path_, resolver());
  } catch (const ConfigError& error) {
    config_ = Config{};
    if (error.message.key == "error.config_not_found")
      log_line("daemon.no_config", {config_path_});
    else
      log_line("daemon.config_error", {localized(error)});
  }
  warn_unsupported(config_);
  remapper_.set_config(config_);
}

void Daemon::reload() {
  const uint32_t vendor = config_.vendor_id, product = config_.product_id;
  if (auto error = reload_config(config_, config_path_, resolver())) {
    log_line("daemon.reload_refused", {localized(*error)});
    return;
  }
  warn_unsupported(config_);
  remapper_.set_config(config_);
  log_line("daemon.reloaded");
  if (config_.vendor_id != vendor || config_.product_id != product) {
    mice_.clear();  // release the previous mouse, look for the new one
    refused_.clear();
    grab_new_devices();
  }
  log_summary(config_, layout_);
}

void Daemon::grab_new_devices() {
  for (const auto& device : scan_input_devices(nullptr)) {
    if (!device.is_mouse || device.vendor != config_.vendor_id ||
        device.product != config_.product_id || mice_.count(device.path) ||
        device.name.rfind(kVirtualDevicePrefix, 0) == 0)
      continue;
    std::string error;
    if (auto mouse = GrabbedMouse::open(device, &error)) {
      log_line("daemon.grabbed", {device.path, device.name});
      refused_.erase(device.path);
      mice_.emplace(device.path, std::move(*mouse));
    } else if (refused_[device.path] != error) {
      refused_[device.path] = error;  // log each new failure once
      log_line("daemon.grab_failed", {device.path, error});
    }
  }
}

void Daemon::handle(GrabbedMouse& mouse, const InputEvent& event) {
  if (verbose_ && event.type == codes::kEvKey && event.value != 2)
    log_line("daemon.key_event", {mouse.info().path, std::to_string(event.code),
                                  event.value ? "down" : "up"});
  if (verbose_ && event.type == codes::kEvRel && event.code == codes::kRelHWheel)
    log_line("daemon.thumb_wheel_event", {std::to_string(event.value)});
  for (const Output& output : remapper_.process(event))
    (output.device == Output::Device::kPointer ? pointer_ : keyboard_)->write(output.event);
}

int Daemon::run() {
  std::string error;
  pointer_ = VirtualDevice::create(VirtualDevice::Kind::kPointer, &error);
  if (pointer_) keyboard_ = VirtualDevice::create(VirtualDevice::Kind::kKeyboard, &error);
  if (!pointer_ || !keyboard_) {
    log_line("daemon.no_uinput", {error});
    return 1;
  }
  remapper_.on_unsupported = [](const Action& action) {
    log_line("daemon.system_unsupported", {action.description});
  };
  load();

  // Hotplug (/dev/input) and config changes, through inotify; SIGHUP
  // reloads, SIGINT/SIGTERM stop cleanly (the mouse is released).
  const int inotify = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
  const int input_watch = inotify_add_watch(inotify, "/dev/input", IN_CREATE | IN_ATTRIB);
  const fs::path config_file = fs::path(config_path_);
  std::error_code ec;
  fs::create_directories(config_file.parent_path(), ec);
  const int config_watch = inotify_add_watch(
      inotify, config_file.parent_path().c_str(), IN_CLOSE_WRITE | IN_MOVED_TO);
  sigset_t signals;
  sigemptyset(&signals);
  sigaddset(&signals, SIGHUP);
  sigaddset(&signals, SIGINT);
  sigaddset(&signals, SIGTERM);
  sigprocmask(SIG_BLOCK, &signals, nullptr);
  const int signal_fd = signalfd(-1, &signals, SFD_NONBLOCK | SFD_CLOEXEC);

  grab_new_devices();
  if (mice_.empty()) log_line("daemon.waiting", {hex_id(config_.vendor_id, config_.product_id)});
  log_summary(config_, layout_);

  for (;;) {
    std::vector<pollfd> fds = {{inotify, POLLIN, 0}, {signal_fd, POLLIN, 0}};
    std::vector<std::string> paths;
    for (auto& [path, mouse] : mice_) {
      fds.push_back({mouse.fd(), POLLIN, 0});
      paths.push_back(path);
    }
    if (poll(fds.data(), fds.size(), -1) < 0) {
      if (errno == EINTR) continue;
      return 1;
    }

    if (fds[1].revents & POLLIN) {
      signalfd_siginfo info{};
      while (::read(signal_fd, &info, sizeof(info)) == sizeof(info)) {
        if (info.ssi_signo == SIGHUP) {
          reload();
        } else {
          log_line("daemon.stopping");
          return 0;  // destructors release the mice and the virtual devices
        }
      }
    }

    if (fds[0].revents & POLLIN) {
      alignas(inotify_event) char buffer[4096];
      bool devices_changed = false, config_changed = false;
      ssize_t n;
      while ((n = ::read(inotify, buffer, sizeof(buffer))) > 0) {
        for (char* p = buffer; p < buffer + n;) {
          const auto* event = reinterpret_cast<const inotify_event*>(p);
          if (event->wd == input_watch) devices_changed = true;
          if (event->wd == config_watch && event->len &&
              config_file.filename() == event->name)
            config_changed = true;
          p += sizeof(inotify_event) + event->len;
        }
      }
      if (config_changed) reload();
      if (devices_changed) grab_new_devices();
    }

    for (size_t i = 2; i < fds.size(); ++i) {
      if (!(fds[i].revents & (POLLIN | POLLERR | POLLHUP))) continue;
      auto& mouse = mice_.at(paths[i - 2]);
      std::vector<InputEvent> events;
      const bool alive = mouse.read_events(events);
      for (const auto& event : events) handle(mouse, event);
      if (!alive) {
        log_line("daemon.released", {paths[i - 2]});
        mice_.erase(paths[i - 2]);
      }
    }
  }
}

void usage(const char* program) { log_line("daemon.usage", {program}); }

}  // namespace

int main(int argc, char** argv) {
  init_i18n_linux();
  std::string config_path = default_config_path();
  bool verbose = false;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--list-devices") == 0) {
      list_devices();
      return 0;
    } else if (std::strcmp(argv[i], "--verbose") == 0) {
      verbose = true;
    } else if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
      config_path = argv[++i];
    } else {
      usage(argv[0]);
      return 2;
    }
  }

  std::string layout = keymap::system_layout();
  if (layout.empty()) {
    layout = "us";
  } else if (!keymap::is_supported_layout(layout)) {
    log_line("daemon.layout_unsupported", {layout});
    layout = "us";
  }
  return Daemon(config_path, layout, verbose).run();
}
