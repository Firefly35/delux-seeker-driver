#include "presets.hpp"

const std::vector<Preset>& action_presets() {
  static const std::vector<Preset> presets = {
      {"preset.group.system", "preset.mission_control", "system mission_control"},
      {"preset.group.system", "preset.app_expose", "system app_expose"},
      {"preset.group.system", "preset.show_desktop", "system show_desktop"},
      {"preset.group.system", "preset.desktop_left", "system desktop_left"},
      {"preset.group.system", "preset.desktop_right", "system desktop_right"},
      {"preset.group.system", "preset.spotlight", "system spotlight"},
      {"preset.group.navigation", "preset.back", "key cmd+left"},
      {"preset.group.navigation", "preset.forward", "key cmd+right"},
      {"preset.group.navigation", "preset.previous_tab", "key ctrl+shift+tab"},
      {"preset.group.navigation", "preset.next_tab", "key ctrl+tab"},
      {"preset.group.navigation", "preset.close_window", "key cmd+w"},
      {"preset.group.editing", "preset.copy", "key cmd+c"},
      {"preset.group.editing", "preset.paste", "key cmd+v"},
      {"preset.group.editing", "preset.cut", "key cmd+x"},
      {"preset.group.editing", "preset.undo", "key cmd+z"},
      {"preset.group.editing", "preset.redo", "key cmd+shift+z"},
      {"preset.group.media", "preset.play_pause", "media play_pause"},
      {"preset.group.media", "preset.next_track", "media next"},
      {"preset.group.media", "preset.previous_track", "media previous"},
      {"preset.group.media", "preset.volume_up", "media volume_up"},
      {"preset.group.media", "preset.volume_down", "media volume_down"},
      {"preset.group.media", "preset.mute", "media mute"},
  };
  return presets;
}

const Preset* find_preset(const std::string& spec) {
  for (const auto& preset : action_presets())
    if (preset.spec == spec) return &preset;
  return nullptr;
}
