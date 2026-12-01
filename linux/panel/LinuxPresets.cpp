/*!************************************************************
 * \file
 * \brief     This file contains the actions offered by the Linux panel
 * \details   The GNOME shortcuts are GNOME's defaults (GNOME 40 and later):
 *            they are wrong if the user changed them. "cmd" is the Super
 *            key on Linux.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "LinuxPresets.hpp"

#include <sstream>

namespace loniric::seekerd {

namespace {

const std::vector<Preset> GNOME_PRESETS = {
    {"preset.group.gnome", "preset.gnome_overview", "key cmd+s"},
    {"preset.group.gnome", "preset.gnome_applications", "key cmd+a"},
    {"preset.group.gnome", "preset.gnome_workspace_left", "key cmd+page_up"},
    {"preset.group.gnome", "preset.gnome_workspace_right", "key cmd+page_down"},
    {"preset.group.gnome", "preset.gnome_lock", "key cmd+l"},
};

const std::vector<Preset> COMMON_PRESETS = {
    {"preset.group.navigation", "preset.back", "key alt+left"},
    {"preset.group.navigation", "preset.forward", "key alt+right"},
    {"preset.group.navigation", "preset.previous_tab", "key ctrl+shift+tab"},
    {"preset.group.navigation", "preset.next_tab", "key ctrl+tab"},
    {"preset.group.navigation", "preset.close_window", "key ctrl+w"},
    {"preset.group.editing", "preset.copy", "key ctrl+c"},
    {"preset.group.editing", "preset.paste", "key ctrl+v"},
    {"preset.group.editing", "preset.cut", "key ctrl+x"},
    {"preset.group.editing", "preset.undo", "key ctrl+z"},
    {"preset.group.editing", "preset.redo", "key ctrl+shift+z"},
    {"preset.group.media", "preset.play_pause", "media play_pause"},
    {"preset.group.media", "preset.next_track", "media next"},
    {"preset.group.media", "preset.previous_track", "media previous"},
    {"preset.group.media", "preset.volume_up", "media volume_up"},
    {"preset.group.media", "preset.volume_down", "media volume_down"},
    {"preset.group.media", "preset.mute", "media mute"},
};

std::vector<Preset> concatenate(const std::vector<Preset> & first,
                                const std::vector<Preset> & second)
{
    std::vector<Preset> result = first;
    result.insert(result.end(), second.begin(), second.end());
    return result;
}

} // namespace

const std::vector<Preset> & getActionPresets(bool gnome)
{
    static const std::vector<Preset> WITH_GNOME = concatenate(GNOME_PRESETS, COMMON_PRESETS);
    return gnome ? WITH_GNOME : COMMON_PRESETS;
}

const Preset * findPreset(const std::vector<Preset> & presets, const std::string & spec)
{
    for (const Preset & preset : presets) {
        if (preset.spec == spec) {
            return &preset;
        }
    }
    return nullptr;
}

bool isGnomeDesktop(const char * xdgCurrentDesktop)
{
    if (xdgCurrentDesktop == nullptr) {
        return false;
    }
    std::istringstream desktops(xdgCurrentDesktop);
    std::string desktop;
    while (std::getline(desktops, desktop, ':')) {
        if (desktop == "GNOME") {
            return true;
        }
    }
    return false;
}

} // namespace loniric::seekerd
