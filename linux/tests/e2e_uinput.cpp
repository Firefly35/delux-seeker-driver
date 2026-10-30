// End-to-end test of the real seekerd binary, without the real mouse: a fake
// Delux and a fake other mouse are created through uinput, seekerd is
// started on them, and what it emits on its virtual devices is read back.
//   e2e_uinput <path to seekerd>
// Needs root and /dev/uinput, and /dev/input nodes that appear live (run it
// on a Linux machine or VM, or in a container sharing the host's /dev: see
// tests/run_e2e.sh). This covers what the unit tests cannot: the grab, the
// uinput devices, hotplug, reload and clean shutdown.

#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
  if (!ok) ++failures;
}

bool wait_until(const std::function<bool()>& condition,
                std::chrono::milliseconds timeout = 5s) {
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    if (condition()) return true;
    std::this_thread::sleep_for(20ms);
  }
  return condition();
}

// A mouse created through uinput, standing for a real one.
class FakeMouse {
 public:
  FakeMouse(const char* name, uint16_t vendor, uint16_t product) {
    fd_ = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) return;
    ioctl(fd_, UI_SET_EVBIT, EV_KEY);
    for (int button = BTN_LEFT; button <= BTN_EXTRA; ++button)
      ioctl(fd_, UI_SET_KEYBIT, button);
    ioctl(fd_, UI_SET_EVBIT, EV_REL);
    for (int rel : {REL_X, REL_Y, REL_WHEEL, REL_HWHEEL, REL_WHEEL_HI_RES,
                    REL_HWHEEL_HI_RES})
      ioctl(fd_, UI_SET_RELBIT, rel);
    ioctl(fd_, UI_SET_EVBIT, EV_MSC);
    ioctl(fd_, UI_SET_MSCBIT, MSC_SCAN);
    uinput_setup setup{};
    setup.id.bustype = BUS_USB;
    setup.id.vendor = vendor;
    setup.id.product = product;
    std::snprintf(setup.name, UINPUT_MAX_NAME_SIZE, "%s", name);
    if (ioctl(fd_, UI_DEV_SETUP, &setup) < 0 || ioctl(fd_, UI_DEV_CREATE) < 0) {
      ::close(fd_);
      fd_ = -1;
    }
  }
  FakeMouse(const FakeMouse&) = delete;
  ~FakeMouse() {
    if (fd_ < 0) return;
    ioctl(fd_, UI_DEV_DESTROY);
    ::close(fd_);
  }
  bool ok() const { return fd_ >= 0; }

  void send(uint16_t type, uint16_t code, int32_t value) {
    input_event ev{};
    ev.type = type;
    ev.code = code;
    ev.value = value;
    [[maybe_unused]] auto n = ::write(fd_, &ev, sizeof(ev));
  }
  void sync() { send(EV_SYN, SYN_REPORT, 0); }
  // A click as a real mouse sends it: scan code, button, report.
  void click(uint16_t button) {
    for (int value : {1, 0}) {
      send(EV_MSC, MSC_SCAN, 0x90000 + (button - BTN_MOUSE));
      send(EV_KEY, button, value);
      sync();
    }
  }

 private:
  int fd_ = -1;
};

// /dev/input/eventN of the device named `name`, once it exists.
std::optional<std::string> node_of(const std::string& name) {
  std::optional<std::string> found;
  wait_until([&] {
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/dev/input", ec)) {
      if (entry.path().filename().string().rfind("event", 0) != 0) continue;
      const int fd = ::open(entry.path().c_str(), O_RDONLY | O_NONBLOCK);
      if (fd < 0) continue;
      char device_name[256] = {};
      ioctl(fd, EVIOCGNAME(sizeof(device_name) - 1), device_name);
      ::close(fd);
      if (name == device_name) {
        found = entry.path().string();
        return true;
      }
    }
    return false;
  });
  return found;
}

// Reader of a virtual device of seekerd.
class Reader {
 public:
  explicit Reader(const std::string& path)
      : fd_(::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC)) {}
  ~Reader() {
    if (fd_ >= 0) ::close(fd_);
  }
  bool ok() const { return fd_ >= 0; }

  // (type, code, value) of the events received within `quiet` of each
  // other, EV_SYN excluded.
  std::vector<std::tuple<int, int, int>> drain(std::chrono::milliseconds quiet = 300ms) {
    std::vector<std::tuple<int, int, int>> events;
    pollfd pfd{fd_, POLLIN, 0};
    while (poll(&pfd, 1, static_cast<int>(quiet.count())) > 0) {
      input_event ev;
      while (::read(fd_, &ev, sizeof(ev)) == sizeof(ev))
        if (ev.type != EV_SYN) events.emplace_back(ev.type, ev.code, ev.value);
    }
    return events;
  }

 private:
  int fd_;
};

std::string read_file(const std::string& path) {
  std::ifstream file(path);
  std::stringstream content;
  content << file.rdbuf();
  return content.str();
}

bool log_has(const std::string& log, const std::string& text, std::chrono::milliseconds timeout = 5s) {
  return wait_until([&] { return read_file(log).find(text) != std::string::npos; }, timeout);
}

size_t log_count(const std::string& log, const std::string& text) {
  const std::string content = read_file(log);
  size_t count = 0;
  for (size_t at = content.find(text); at != std::string::npos; at = content.find(text, at + 1)) ++count;
  return count;
}

void write_config(const fs::path& path, const std::string& text) {
  const fs::path temp = path.string() + ".tmp";
  std::ofstream(temp) << text;
  fs::rename(temp, path);  // atomic, like the panel: IN_MOVED_TO
}

// True if nobody else holds an exclusive grab on `node`.
bool grabbable(const std::string& node) {
  const int fd = ::open(node.c_str(), O_RDONLY | O_NONBLOCK);
  if (fd < 0) return false;
  const bool free = ioctl(fd, EVIOCGRAB, 1) == 0;
  if (free) ioctl(fd, EVIOCGRAB, 0);
  ::close(fd);
  return free;
}

using Events = std::vector<std::tuple<int, int, int>>;

Events keys(std::initializer_list<std::pair<int, int>> codes_values) {
  Events events;
  for (const auto& [code, value] : codes_values) events.emplace_back(EV_KEY, code, value);
  return events;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::printf("usage: %s <path to seekerd>\n", argv[0]);
    return 2;
  }
  const fs::path dir = fs::temp_directory_path() / "seekerd_e2e";
  fs::remove_all(dir);
  fs::create_directories(dir);
  const fs::path config = dir / "seekerd.conf";
  const std::string log = (dir / "seekerd.log").string();
  write_config(config,
               "button4 = key ctrl+z\n"
               "button5 = media mute\n"
               "middle = system mission_control\n");

  auto delux = std::make_unique<FakeMouse>("Fake Delux Seeker", 0x320F, 0x2218);
  FakeMouse other("Fake Other Mouse", 0x046D, 0xC069);
  check(delux->ok() && other.ok(), "fake mice created through uinput");
  const auto delux_node = node_of("Fake Delux Seeker");
  const auto other_node = node_of("Fake Other Mouse");
  check(delux_node && other_node, "fake mice visible in /dev/input");
  if (failures) return 1;

  const pid_t pid = fork();
  if (pid == 0) {
    const int out = ::open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    dup2(out, STDERR_FILENO);
    setenv("SEEKERD_LANG", "en", 1);
    setenv("SEEKERD_KEYBOARD_LAYOUT", "us", 1);
    execl(argv[1], argv[1], "--config", config.c_str(), "--verbose", nullptr);
    _exit(127);
  }

  // Startup: virtual devices, grab of the Delux only, warnings.
  const auto pointer_node = node_of("seekerd virtual pointer");
  const auto keyboard_node = node_of("seekerd virtual keyboard");
  check(pointer_node && keyboard_node, "seekerd creates its virtual pointer and keyboard");
  check(log_has(log, "seekerd: remapping " + *delux_node), "seekerd grabs the fake Delux");
  check(!grabbable(*delux_node), "the Delux is grabbed exclusively");
  check(grabbable(*other_node), "the other mouse is left alone");
  check(log_has(log, "“system mission_control” is a macOS shortcut"),
        "system actions are reported as unsupported");
  if (!pointer_node || !keyboard_node) {
    kill(pid, SIGTERM);
    waitpid(pid, nullptr, 0);
    std::printf("%s\n", read_file(log).c_str());
    return 1;
  }

  Reader pointer(*pointer_node), keyboard(*keyboard_node);
  check(pointer.ok() && keyboard.ok(), "virtual devices readable");
  const Events ctrl_z = keys({{KEY_LEFTCTRL, 1}, {KEY_Z, 1}, {KEY_Z, 0}, {KEY_LEFTCTRL, 0}});

  // Remapping on the Delux: rear button → ctrl+z, front button → mute.
  delux->click(BTN_SIDE);
  check(keyboard.drain() == ctrl_z, "rear button sends ctrl+z on the virtual keyboard");
  delux->click(BTN_EXTRA);
  check(keyboard.drain() == keys({{KEY_MUTE, 1}, {KEY_MUTE, 0}}), "front button sends mute");
  check(pointer.drain().empty(), "remapped buttons never reach the pointer");

  // Pass-through: movement and left click, on the pointer only.
  delux->send(EV_REL, REL_X, 7);
  delux->send(EV_REL, REL_Y, -3);
  delux->sync();
  delux->click(BTN_LEFT);
  check(pointer.drain() == (Events{{EV_REL, REL_X, 7}, {EV_REL, REL_Y, -3},
                                   {EV_KEY, BTN_LEFT, 1}, {EV_KEY, BTN_LEFT, 0}}),
        "movement and left click reach the virtual pointer unchanged");
  check(keyboard.drain().empty(), "pass-through events never reach the keyboard");

  // The other mouse's rear button is not remapped.
  other.click(BTN_SIDE);
  check(keyboard.drain().empty() && pointer.drain().empty(),
        "the other mouse's rear button is not remapped");

  // Hotplug: unplug, then plug the Delux back.
  delux.reset();
  check(log_has(log, " unplugged") && log_count(log, "seekerd: remapping ") == 1,
        "unplugging is noticed");
  delux = std::make_unique<FakeMouse>("Fake Delux Seeker", 0x320F, 0x2218);
  check(wait_until([&] { return log_count(log, "seekerd: remapping ") == 2; }),
        "the Delux is grabbed again once plugged back in");
  delux->click(BTN_SIDE);
  check(keyboard.drain() == ctrl_z, "remapping works again after replugging");

  // Reload when the file changes.
  write_config(config, "button4 = key ctrl+y\n");
  check(log_has(log, "seekerd: configuration reloaded"), "a changed config is reloaded");
  delux->click(BTN_SIDE);
  check(keyboard.drain() == keys({{KEY_LEFTCTRL, 1}, {KEY_Y, 1}, {KEY_Y, 0}, {KEY_LEFTCTRL, 0}}),
        "the reloaded mapping applies");
  delux->click(BTN_EXTRA);
  check(pointer.drain() == (Events{{EV_KEY, BTN_EXTRA, 1}, {EV_KEY, BTN_EXTRA, 0}}),
        "a button no longer mapped reaches the pointer again");

  // Clean shutdown: mouse released, virtual devices gone.
  const auto delux_node_now = node_of("Fake Delux Seeker");
  kill(pid, SIGTERM);
  int status = 0;
  const bool exited = wait_until([&] { return waitpid(pid, &status, WNOHANG) == pid; });
  if (!exited) {
    kill(pid, SIGKILL);
    waitpid(pid, &status, 0);
  }
  check(exited && WIFEXITED(status) && WEXITSTATUS(status) == 0,
        "seekerd stops cleanly on SIGTERM");
  check(log_has(log, "seekerd: stopping, mouse released", 0ms), "seekerd logs its shutdown");
  check(delux_node_now && grabbable(*delux_node_now), "the Delux is released on exit");
  check(wait_until([] {
          std::error_code ec;
          for (const auto& entry : fs::directory_iterator("/dev/input", ec)) {
            const int fd = ::open(entry.path().c_str(), O_RDONLY | O_NONBLOCK);
            if (fd < 0) continue;
            char name[256] = {};
            ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
            ::close(fd);
            if (std::string(name).rfind("seekerd virtual", 0) == 0) return false;
          }
          return true;
        }),
        "the virtual devices are removed on exit");

  if (failures) {
    std::printf("--- seekerd log\n%s", read_file(log).c_str());
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("e2e_uinput: OK\n");
  return 0;
}
