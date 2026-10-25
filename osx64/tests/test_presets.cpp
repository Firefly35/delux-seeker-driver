// Every panel preset must produce a config seekerd accepts. A misspelled
// preset would go unnoticed until clicked in the panel, which would then
// refuse to save: this test catches it beforehand. (That every label key
// exists in the catalogs is checked by test_i18n.)

#include <cstdio>
#include <set>
#include <sstream>
#include <string>

#include "config.hpp"
#include "keymap.hpp"
#include "presets.hpp"

int main() {
  int failures = 0;
  std::set<std::string> specs, labels;
  for (const auto& preset : action_presets()) {
    try {
      std::istringstream input("middle = " + preset.spec + "\n");
      const Config config = parse_config(input, keymap::resolve_code);
      if (config.buttons.at(2).description != preset.spec) {
        std::printf("FAIL: \"%s\" read back differently\n", preset.spec.c_str());
        ++failures;
      }
    } catch (const ConfigError& error) {
      std::printf("FAIL: preset \"%s\" rejected: %s\n",
                  preset.label_key.c_str(), error.what());
      ++failures;
    }
    if (!specs.insert(preset.spec).second ||
        !labels.insert(preset.label_key).second) {
      std::printf("FAIL: duplicate preset \"%s\"\n", preset.label_key.c_str());
      ++failures;
    }
    if (find_preset(preset.spec) != &preset) {
      std::printf("FAIL: find_preset(\"%s\")\n", preset.spec.c_str());
      ++failures;
    }
  }
  if (action_presets().size() < 20) {
    std::printf("FAIL: truncated preset list (%zu)\n", action_presets().size());
    ++failures;
  }
  if (find_preset("key cmd+k") != nullptr) {
    std::printf("FAIL: find_preset outside the presets\n");
    ++failures;
  }
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_presets: OK (%zu presets)\n", action_presets().size());
  return 0;
}
