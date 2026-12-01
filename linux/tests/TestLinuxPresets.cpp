/*!************************************************************
 * \file
 * \brief     Tests of the Linux panel's actions
 * \details   Every preset must produce a config seekerd accepts, in each
 *            supported keyboard layout: a misspelled preset would go
 *            unnoticed until clicked in the panel, which would then refuse
 *            to save. Also checks the GNOME desktop detection. (That every
 *            label key exists in the catalogs is checked by the catalogs
 *            test.)
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include <cstdio>
#include <set>
#include <sstream>
#include <string>

#include "LinuxPresets.hpp"
#include "config.hpp"
#include "keymap_linux.hpp"

namespace {

using namespace loniric::seekerd;

int failureCount = 0;

void check(bool condition, const std::string & what)
{
    if (!condition) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failureCount;
    }
}

void testPresetsParse(bool gnome, const std::string & layout)
{
    const KeyResolver resolver = [layout](const std::string & name) {
        return keymap::resolve(name, layout);
    };
    const std::vector<Preset> & presets = getActionPresets(gnome);
    std::set<std::string> specs;
    std::set<std::string> labels;
    for (const Preset & preset : presets) {
        const std::string context = preset.spec + " (" + layout + ")";
        try {
            std::istringstream input("middle = " + preset.spec + "\n");
            const Config config = parse_config(input, resolver);
            check(config.buttons.at(2).description == preset.spec, "read back: " + context);
        } catch (const ConfigError &) {
            check(false, "rejected by seekerd's parser: " + context);
        }
        check(specs.insert(preset.spec).second, "duplicate spec: " + preset.spec);
        check(labels.insert(preset.labelKey).second, "duplicate label: " + preset.labelKey);
        check(findPreset(presets, preset.spec) == &preset, "findPreset: " + preset.spec);
    }
}

void testGnomeGroup()
{
    const std::vector<Preset> & plain = getActionPresets(false);
    const std::vector<Preset> & gnome = getActionPresets(true);
    for (const Preset & preset : plain) {
        check(preset.groupKey != "preset.group.gnome", "GNOME preset outside GNOME: " + preset.spec);
    }
    check(!gnome.empty() && gnome.front().groupKey == "preset.group.gnome",
          "GNOME group first on GNOME");
    check(gnome.size() > plain.size(), "GNOME adds presets");
}

void testGnomeDetection()
{
    check(isGnomeDesktop("GNOME"), "GNOME");
    check(isGnomeDesktop("ubuntu:GNOME"), "ubuntu:GNOME (Ubuntu)");
    check(isGnomeDesktop("GNOME-Classic:GNOME"), "GNOME-Classic:GNOME");
    check(!isGnomeDesktop("KDE"), "KDE");
    check(!isGnomeDesktop("GNOME-Flashback"), "GNOME-Flashback alone");
    check(!isGnomeDesktop(""), "empty");
    check(!isGnomeDesktop(nullptr), "unset");
}

} // namespace

int main()
{
    for (const bool gnome : {false, true}) {
        for (const char * layout : {"us", "fr"}) {
            testPresetsParse(gnome, layout);
        }
    }
    testGnomeGroup();
    testGnomeDetection();
    if (failureCount > 0) {
        std::printf("%d failure(s)\n", failureCount);
        return 1;
    }
    std::printf("TestLinuxPresets: OK\n");
    return 0;
}
