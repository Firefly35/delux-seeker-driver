#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <notify.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "config.hpp"
#include "device_watch.hpp"
#include "event_tap.hpp"
#include "i18n.hpp"
#include "i18n_macos.hpp"
#include "keymap.hpp"
#include "localized.hpp"
#include "reload_notification.hpp"

namespace {

std::string default_config_path() {
  const char* home = std::getenv("HOME");
  return std::string(home ? home : "") + "/.config/seekerd.conf";
}

// With the "prompt" option, macOS shows its dialog and itself adds the
// requester to Settings → Accessibility (switch off). When launched from a
// terminal, the requester is the terminal app, not seekerd.
bool request_accessibility() {
  const void* keys[] = {kAXTrustedCheckOptionPrompt};
  const void* values[] = {kCFBooleanTrue};
  CFDictionaryRef options = CFDictionaryCreate(
      kCFAllocatorDefault, keys, values, 1, &kCFTypeDictionaryKeyCallBacks,
      &kCFTypeDictionaryValueCallBacks);
  const bool trusted = AXIsProcessTrustedWithOptions(options);
  CFRelease(options);
  return trusted;
}

void log_summary(const Config& config) {
  char mouse[16];
  std::snprintf(mouse, sizeof(mouse), "0x%04X:0x%04X", config.vendor_id,
                config.product_id);
  const char* wheel = config.wheel_left && config.wheel_right ? "daemon.wheel.both"
                      : config.wheel_left                     ? "daemon.wheel.left"
                      : config.wheel_right                    ? "daemon.wheel.right"
                                                              : "daemon.wheel.none";
  log_line("daemon.active", {mouse, std::to_string(config.buttons.size()),
                             i18n::text(wheel)});
  if (!config.require_device) log_line("daemon.no_presence");
}

void usage(const char* program) { log_line("daemon.usage", {program}); }

}  // namespace

int main(int argc, char** argv) {
  init_i18n_macos();
  std::string config_path = default_config_path();
  bool verbose = false;

  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--list-devices") == 0) {
      DeviceWatch::list_pointing_devices();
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

  // Started at login by launchd, seekerd must not exit for a missing or
  // invalid config (launchd would restart it in a loop): it runs without any
  // mapping until the panel writes a config and notifies it.
  Config config;
  try {
    config = load_config(config_path, keymap::resolve_code);
  } catch (const ConfigError& error) {
    if (error.message.key == "error.config_not_found")
      log_line("daemon.no_config", {config_path});
    else
      log_line("daemon.config_error", {localized(error)});
  }

  // Exiting here would make launchd restart seekerd, and show the permission
  // dialog again, every 10 s: ask once, then wait for the switch.
  if (!request_accessibility()) {
    log_line("daemon.no_accessibility");
    while (!AXIsProcessTrusted()) sleep(2);
    log_line("daemon.accessibility_granted");
  }

  DeviceWatch watch(config.vendor_id, config.product_id);
  watch.start();

  EventTap tap(config, watch, verbose);
  if (!tap.start()) {
    log_line("daemon.tap_refused");
    return 1;
  }

  // The panel posts this notification after every save. The block runs on
  // the main queue, hence on the same thread as the tap callback: no race
  // on `config`.
  Config* current = &config;
  const uint32_t vendor_id = config.vendor_id;
  const uint32_t product_id = config.product_id;
  int token = 0;
  notify_register_dispatch(kReloadNotification, &token,
                           dispatch_get_main_queue(), ^(int) {
    if (auto error = reload_config(*current, config_path, keymap::resolve_code)) {
      log_line("daemon.reload_refused", {localized(*error)});
      return;
    }
    if (current->vendor_id != vendor_id || current->product_id != product_id)
      log_line("daemon.vid_pid_changed");
    log_line("daemon.reloaded");
    log_summary(*current);
  });

  log_summary(config);
  CFRunLoopRun();
  return 0;
}
