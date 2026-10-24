#pragma once

#include <string>
#include <vector>

// Actions offered by the panel, as config text. Group and label are catalog
// keys, rendered by the panel in the user's language.
struct Preset {
  std::string group_key;  // display section
  std::string label_key;
  std::string spec;       // directive value, e.g. "system mission_control"
};

const std::vector<Preset>& action_presets();

// Preset whose directive value is `spec`, or nullptr for a custom action.
const Preset* find_preset(const std::string& spec);
