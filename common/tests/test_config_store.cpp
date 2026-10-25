// The panel's core guarantee: it never corrupts the config file. A rejected
// action leaves the file untouched BYTE FOR BYTE and does not notify
// seekerd; a manual edit made while the panel is open survives the next
// save.

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/config_store.hpp"
#include "fake_resolver.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

const std::string kDir = "store_test_dir";
const std::string kPath = kDir + "/seekerd.conf";

std::string read(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  std::ostringstream content;
  content << file.rdbuf();
  return content.str();
}

void write(const std::string& path, const std::string& text) {
  std::ofstream(path, std::ios::binary) << text;
}

bool exists(const std::string& path) { return std::ifstream(path).good(); }

void cleanup() {
  std::remove(kPath.c_str());
  std::remove((kPath + ".tmp").c_str());
  std::remove(kDir.c_str());
}

}  // namespace

int main() {
  cleanup();
  int notifications = 0;
  ConfigStore store(kPath, fake_resolve, [&] { ++notifications; });

  // Missing file and directory: empty config, then created on first apply.
  CHECK(!store.load().has_value());
  CHECK(!store.spec_for("button4").has_value());
  CHECK(!store.apply({"button4", "system mission_control"}).has_value());
  CHECK(read(kPath) == "button4 = system mission_control\n");
  CHECK(store.spec_for("button4") == "system mission_control");
  CHECK(notifications == 1);
  CHECK(!exists(kPath + ".tmp"));

  // Invalid action: rejected, file untouched byte for byte, no notification,
  // current value unchanged.
  const std::string before = read(kPath);
  const auto error = store.apply({"button5", "key cmd+xyzzy"});
  CHECK(error.has_value());
  CHECK(error && error->message.key == "store.rejected");
  CHECK(error && error->cause &&
        error->cause->message.key == "error.unresolvable_key");
  CHECK(read(kPath) == before);
  CHECK(notifications == 1);
  CHECK(!store.spec_for("button5").has_value());
  CHECK(!exists(kPath + ".tmp"));

  // Manual edit while the panel is open: preserved.
  write(kPath, "# à la main\nbutton4 = system mission_control\n"
               "vendor_id = 0x1234\n");
  CHECK(!store.apply({"middle", "media mute"}).has_value());
  CHECK(read(kPath) == "# à la main\nbutton4 = system mission_control\n"
                       "vendor_id = 0x1234\nmiddle = media mute\n");
  CHECK(notifications == 2);

  // Back to the default behavior: directive removed.
  CHECK(!store.apply({"button4", std::nullopt}).has_value());
  CHECK(read(kPath) == "# à la main\nvendor_id = 0x1234\nmiddle = media mute\n");
  CHECK(!store.spec_for("button4").has_value());

  // File made invalid by hand: load() reports it, apply() refuses to write
  // unless the action itself repairs it.
  write(kPath, "buton4 = key cmd+left\n");
  CHECK(store.load().has_value());
  CHECK(store.apply({"middle", "media next"}).has_value());
  CHECK(read(kPath) == "buton4 = key cmd+left\n");

  cleanup();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_config_store: OK\n");
  return 0;
}
