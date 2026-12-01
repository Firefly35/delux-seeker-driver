/*!************************************************************
 * \file
 * \brief     Actions offered by the Linux panel
 * \details   Linux shortcuts (ctrl+c, alt+left…), media keys, and the
 *            default GNOME shortcuts when the desktop is GNOME.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERPANEL_LINUXPRESETS_HPP
#define SEEKERPANEL_LINUXPRESETS_HPP

#include <string>
#include <vector>

namespace loniric::seekerd {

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

} // namespace loniric::seekerd

#endif //SEEKERPANEL_LINUXPRESETS_HPP
