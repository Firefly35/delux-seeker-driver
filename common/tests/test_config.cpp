// Config parser tests. The failure mode targeted is not "the parser crashes"
// but "an invalid line is silently ignored": every error case checks that an
// EXPLICIT rejection happens, and every valid case checks the parsed
// CONTENT, not just the absence of an exception.

#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/config.hpp"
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

Config parse(const std::string& text) {
  std::istringstream input(text);
  return parse_config(input, fake_resolve);
}

// true if the text is rejected with the expected message key (and, when
// given, on the expected line).
bool rejected(const std::string& text, const std::string& key, int line = 0) {
  try {
    parse(text);
    return false;
  } catch (const ConfigError& error) {
    return error.message.key == key && (line == 0 || error.line == line);
  }
}

// The error raised by `text`, for checks on its arguments.
ConfigError error_of(const std::string& text) {
  try {
    parse(text);
  } catch (const ConfigError& error) {
    return error;
  }
  return ConfigError({"(none)", {}});
}

void test_valid_config() {
  const Config config = parse(
      "# commentaire\n"
      "\n"
      "vendor_id = 0x320F\n"
      "product_id = 0x2218\n"
      "require_device = no\n"
      "middle = key cmd+shift+space\n"
      "button4 = key cmd+left\n"
      "button5 = media play_pause\n"
      "wheel_left = key ctrl+left\n"
      "wheel_threshold = 5\n");

  CHECK(config.vendor_id == 0x320F);
  CHECK(config.product_id == 0x2218);
  CHECK(config.require_device == false);
  CHECK(config.buttons.size() == 3);

  // middle → CoreGraphics button 2, cmd+shift+space.
  CHECK(config.buttons.count(2) == 1);
  CHECK(config.buttons.at(2).type == Action::Type::kKey);
  CHECK(config.buttons.at(2).modifiers == (kModCmd | kModShift));
  CHECK(config.buttons.at(2).keycode == 1000);  // fake "space"

  // button4 (human) → CoreGraphics button 3.
  CHECK(config.buttons.count(3) == 1);
  CHECK(config.buttons.at(3).modifiers == kModCmd);
  CHECK(config.buttons.at(3).keycode == 1001);  // fake "left"

  // button5 → CoreGraphics button 4, media action.
  CHECK(config.buttons.count(4) == 1);
  CHECK(config.buttons.at(4).type == Action::Type::kMedia);
  CHECK(config.buttons.at(4).media_key == MediaKey::kPlayPause);

  CHECK(config.wheel_left.has_value());
  CHECK(!config.wheel_right.has_value());
  CHECK(config.wheel_threshold == 5);
}

void test_defaults() {
  const Config config = parse("button4 = key cmd+left\n");
  CHECK(config.vendor_id == 0x320F);
  CHECK(config.product_id == 0x2218);
  CHECK(config.require_device == true);
  CHECK(config.wheel_threshold == 3);
}

void test_invalid_inputs_are_rejected() {
  // The dreaded case: a silently ignored typo.
  CHECK(rejected("buton4 = key cmd+left\n", "error.unknown_button"));
  CHECK(rejected("button4 = key cmd+xyzzy\n", "error.unresolvable_key"));
  CHECK(rejected("button4 = key smd+left\n", "error.unknown_modifier"));
  CHECK(rejected("button4 = media playpause\n", "error.unknown_media_key"));
  CHECK(rejected("button4 = launch safari\n", "error.unknown_action_type"));
  CHECK(rejected("button4 =\n", "error.empty_value"));
  CHECK(rejected("button4\n", "error.missing_equals"));
  CHECK(rejected("button4 = key\n", "error.key_without_combo"));
  CHECK(rejected("button4 = key cmd+left extra\n", "error.trailing_text"));
  CHECK(rejected("button4 = key cmd++left\n", "error.malformed_combo"));
  CHECK(rejected("vendor_id = zzz\n", "error.invalid_number"));
  CHECK(rejected("vendor_id = 0x12345\n", "error.invalid_number"));
  CHECK(rejected("require_device = oui\n", "error.invalid_bool"));
  CHECK(rejected("wheel_threshold = 0\n", "error.threshold_out_of_range"));
  // Line number carried by the error (the 2nd line is the faulty one).
  CHECK(rejected("button4 = key cmd+left\nbuton5 = key cmd+right\n",
                 "error.unknown_button", 2));
  // The offending text travels as an argument, for the user to see.
  CHECK(error_of("buton4 = key cmd+left\n").message.args ==
        std::vector<std::string>{"buton4"});
  CHECK(error_of("button4 = key smd+left\n").message.args ==
        std::vector<std::string>{"smd"});
}

void test_left_right_forbidden() {
  CHECK(rejected("left = key cmd+left\n", "error.left_right_forbidden"));
  CHECK(rejected("right = key cmd+left\n", "error.left_right_forbidden"));
  CHECK(rejected("button1 = key cmd+left\n", "error.left_right_forbidden"));
  CHECK(rejected("button2 = key cmd+left\n", "error.left_right_forbidden"));
}

void test_duplicates_rejected() {
  CHECK(rejected("button4 = key cmd+left\nbutton4 = key cmd+right\n",
                 "error.defined_twice", 2));
  CHECK(rejected("wheel_left = key ctrl+left\nwheel_left = key ctrl+right\n",
                 "error.defined_twice", 2));
}

void test_resolver_gets_the_key_name_only() {
  std::vector<std::string> asked;
  const KeyResolver recording = [&asked](const std::string& name) {
    asked.push_back(name);
    return fake_resolve(name);
  };
  std::istringstream input("button4 = key cmd+shift+left\nmiddle = media mute\n");
  const Config config = parse_config(input, recording);
  CHECK(asked == std::vector<std::string>{"left"});  // never "cmd+shift+left"
  CHECK(config.buttons.at(3).keycode == 1001);
  CHECK(config.buttons.at(3).modifiers == (kModCmd | kModShift));
}

void test_system_actions() {
  const Config config = parse(
      "middle = system mission_control\n"
      "button4 = system desktop_left\n"
      "button5 = system app_expose\n");
  CHECK(config.buttons.at(2).type == Action::Type::kSystem);
  CHECK(config.buttons.at(2).system_action == SystemAction::kMissionControl);
  CHECK(config.buttons.at(3).system_action == SystemAction::kDesktopLeft);
  CHECK(config.buttons.at(4).system_action == SystemAction::kAppExpose);
  CHECK(rejected("middle = system launchpad\n", "error.unknown_system_action"));
  CHECK(rejected("middle = system\n", "error.system_without_action"));
  CHECK(rejected("middle = system spotlight now\n", "error.trailing_text"));
}

void write_file(const std::string& path, const std::string& text) {
  std::ofstream(path) << text;
}

void test_reload_keeps_config_on_error() {
  const std::string path = "test_reload.conf";
  write_file(path, "button4 = key cmd+left\n");
  Config config = load_config(path, fake_resolve);
  CHECK(config.buttons.size() == 1);

  // Broken config: the current mapping must survive.
  write_file(path, "button4 = key cmd+left\nbuton5 = media next\n");
  const auto error = reload_config(config, path, fake_resolve);
  CHECK(error.has_value());
  CHECK(error && error->message.key == "error.unknown_button");
  CHECK(error && error->line == 2 && error->path == path);
  CHECK(config.buttons.size() == 1);
  CHECK(config.buttons.count(3) == 1);

  // Valid config: replaced.
  write_file(path, "button5 = media next\nmiddle = system spotlight\n");
  CHECK(!reload_config(config, path, fake_resolve).has_value());
  CHECK(config.buttons.size() == 2);
  CHECK(config.buttons.count(3) == 0);
  CHECK(config.buttons.at(2).system_action == SystemAction::kSpotlight);

  std::remove(path.c_str());
}

}  // namespace

int main() {
  test_resolver_gets_the_key_name_only();
  test_system_actions();
  test_reload_keeps_config_on_error();
  test_valid_config();
  test_defaults();
  test_invalid_inputs_are_rejected();
  test_left_right_forbidden();
  test_duplicates_rejected();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_config: OK\n");
  return 0;
}
