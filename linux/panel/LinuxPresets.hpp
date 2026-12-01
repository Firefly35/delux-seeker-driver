/*!************************************************************
 * \file
 * \brief     Actions offered by the Linux panel
 * \details   Linux shortcuts (ctrl+c, alt+left…), media keys, and the
 *            default GNOME shortcuts when the desktop is GNOME.
 * \copyright Copyright (c) 2026 Loïc Touraine\n
 *            SPDX-License-Identifier: MIT
 ***************************************************************/

#ifndef SEEKERPANEL_LINUXPRESETS_HPP
#define SEEKERPANEL_LINUXPRESETS_HPP

#include <string>
#include <vector>

namespace org::seekerd {

// An action as config text. Group and label are catalog keys.
struct Preset
{
    std::string groupKey;
    std::string labelKey;
    std::string spec;  // directive value, e.g. "key ctrl+c"
};

// Presets in display order; the GNOME group comes first when `gnome`.
const std::vector<Preset> & getActionPresets(bool gnome);

// Preset of `presets` whose directive value is `spec`, or nullptr.
const Preset * findPreset(const std::vector<Preset> & presets, const std::string & spec);

// True if XDG_CURRENT_DESKTOP (a colon-separated list, e.g. "ubuntu:GNOME")
// names GNOME. `xdgCurrentDesktop` may be null.
bool isGnomeDesktop(const char * xdgCurrentDesktop);

} // namespace org::seekerd

#endif //SEEKERPANEL_LINUXPRESETS_HPP
