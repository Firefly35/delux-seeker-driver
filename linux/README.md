# seekerd for Linux

Two programs: the daemon `seekerd`, which remaps the buttons, and
`seeker-panel`, its settings panel (Qt 6).

The daemon grabs the Delux Seeker M618XSU's own input nodes (evdev
`EVIOCGRAB`, matched by VID/PID `0x320F:0x2218`) and re-emits their events
through two uinput virtual devices: a pointer that clones the mouse, and a
keyboard that sends the remapped actions. Since only the Delux's nodes are
grabbed, other mice are never touched.

It reads the same config file as on macOS (`~/.config/seekerd.conf`, syntax
in `../osx64/seekerd.conf.example`), parsed by the shared core in
`../common/`. Differences on Linux:
- `cmd` is the Super key; `fn` has no Linux equivalent and is ignored;
- `system …` actions (Mission Control, Exposé…) are macOS shortcuts: they
  are reported at load and ignored;
- `require_device` has no effect: only the Delux's own events are remapped;
- a single character (`key ctrl+z`) depends on the keyboard layout, because
  evdev sends physical key positions: on AZERTY, "z" is the key QWERTY calls
  W. Supported layouts: `us` and `fr`, read from `SEEKERD_KEYBOARD_LAYOUT`,
  then `XKB_DEFAULT_LAYOUT`, then `XKBLAYOUT` in `/etc/default/keyboard`
  (Debian, Ubuntu); `us` otherwise. Named keys (`left`, `space`, `f5`) and
  media keys do not depend on the layout.

The config is reloaded when the file changes (inotify) or on `SIGHUP`; the
mouse is picked up again when it is plugged back in.

## Settings panel

`seeker-panel` edits the config file like the macOS Seeker Panel, with the
same mouse visuals (shared drawing, `../common/src/MouseViews.cpp`): click
a control on the mouse, then pick its action. The file is re-read before
each change, validated with seekerd's parser (an invalid action is refused
and the file left untouched), and written atomically; seekerd reloads it by
itself. The status bar shows whether seekerd is running.

Actions offered: navigation (`alt+left`…), editing (`ctrl+c`…), media keys,
and a custom action. On GNOME (`XDG_CURRENT_DESKTOP` naming GNOME), a "GNOME
desktop" group adds GNOME's default shortcuts (overview `cmd+s`,
applications, workspaces, lock): they are wrong if the user changed them.
`cmd` is the Super key.

Visual checks without a screen:
`QT_QPA_PLATFORM=offscreen seeker-panel --view thumb|finger --select button4
--hover wheel_left --appearance light|dark --snapshot out.png`.

Qt 6 is under the LGPLv3: the panel links it dynamically (the distribution's
Qt libraries); a binary distribution must ship the LGPL notice and let users
replace those libraries.

## Build and test

From this `linux/` directory (needs CMake ≥ 3.20 and a C++20 compiler; the
panel also needs Qt 6 Widgets, e.g. `qt6-base-dev` and, for its test,
`qt6-qpa-plugins` on Debian and Ubuntu — without Qt, only the daemon is
built, unless `-DSEEKERD_REQUIRE_PANEL=ON` makes it an error):

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

On a non-Linux machine, the same commands build and test the portable part
only (event translation, key resolution, panel actions, shared core). CI:
`../.github/workflows/linux.yml` (Qt required there).

`tests/TestPanelWindow.cpp` drives the real panel window without a screen:
a click on a marker selects its control, the action radios and the custom
field write the config, a rejected action leaves it untouched.

### End-to-end test

`tests/e2e_uinput.cpp` runs the real `seekerd` on fake mice created through
uinput (a "Delux" with VID/PID `320f:2218` and another mouse) and reads
what it emits on its virtual devices: exclusive grab of the Delux only,
remapped buttons (exact key sequences), movement and clicks passed through,
unplug and replug, reload of a config replaced by rename, clean shutdown on
SIGTERM. It needs root and `/dev/uinput`, so it is not part of `ctest`:

```
tests/run_e2e.sh      # from macOS or Linux, through Docker (e.g. Colima)
```

The script builds and runs it in a privileged Ubuntu 24.04 container with
the repository mounted read-only. With Colima, the repository must be under
the home directory (the only folder shared with the VM).

## Install

### From a release

Each GitHub release carries `seekerd-<version>-linux-x86_64.tar.gz`, built
on Ubuntu 24.04: it needs a glibc and a Qt 6 at least as recent as that
release's (Qt 6.4). It holds the same files as an install from source, under
`/usr/local` and `/etc/udev`. On another distribution or architecture, build
from source.

```
sudo apt install libqt6widgets6t64       # Qt 6 runtime (Ubuntu 24.04 name)
sudo apt install qt6-wayland             # optional: native Wayland window
sudo tar -xzf seekerd-<version>-linux-x86_64.tar.gz -C /
sudo udevadm control --reload && sudo udevadm trigger
sudo modprobe uinput
systemctl --user daemon-reload
systemctl --user enable --now seekerd
```

Qt is not shipped in the archive: it comes from the distribution, linked
dynamically (LGPLv3).

### From source

After the build above, from `linux/`:

```
sudo cmake --install build
sudo udevadm control --reload && sudo udevadm trigger
sudo modprobe uinput
systemctl --user daemon-reload
systemctl --user enable --now seekerd
journalctl --user -u seekerd -f      # log
```

This installs `seekerd` and `seeker-panel` (with its desktop entry, under
`share/applications`, and its icon, under `share/icons/hicolor`) in
`/usr/local/bin` with their catalogs, the udev
rule in `/etc/udev/rules.d/70-seekerd.rules` (access to the mouse and to
`/dev/uinput` for the user at the seat, no root needed), `uinput` in
`/usr/local/lib/modules-load.d` (loaded at boot), and the systemd user unit.

`seekerd --list-devices` lists the mice with their VID/PID and node.

## Uninstall

There is no uninstall target: undo what the install put in place. The
files to remove are listed by the release archive, or, for an install from
source, by the manifest `cmake --install` writes in `linux/build/`: use the
line that matches.

```
systemctl --user disable --now seekerd
tar -tzf seekerd-<version>-linux-x86_64.tar.gz | sed 's|^\.||' | xargs -d '\n' sudo rm -f
xargs -d '\n' sudo rm -f < build/install_manifest.txt    # from source, in linux/
sudo rm -rf /usr/local/share/seekerd
systemctl --user daemon-reload
sudo udevadm control --reload && sudo udevadm trigger
```

Without the archive or the build directory, remove the files by name
(default prefix `/usr/local`):

```
sudo rm -f /usr/local/bin/seekerd /usr/local/bin/seeker-panel \
  /usr/local/share/applications/seeker-panel.desktop \
  /usr/local/share/icons/hicolor/*/apps/seeker-panel.svg \
  /usr/local/lib/systemd/user/seekerd.service \
  /usr/local/lib/modules-load.d/uinput.conf \
  /etc/udev/rules.d/70-seekerd.rules
```

The user settings stay in place: `~/.config/seekerd.conf` (button
mapping) and `~/.config/seekerd/panel.conf` (panel view); remove them by
hand if wanted. `uinput` stays loaded until the next reboot and is no
longer loaded at boot; do not unload it with `modprobe -r`, other software
(Steam, gamepad tools) may use it.

## Status

Run by the author on a real machine with the Delux Seeker M618XSU.

Automated tests, run on Linux (Ubuntu 24.04 aarch64, GCC 13, Qt 6.4, in a
Colima VM): unit tests, the hard-coded event codes checked against the
kernel headers (`src/codes.hpp`), the end-to-end test above on fake mice,
and the panel window test; the release archive is checked by hand
(extracted in a bare Ubuntu 24.04 with only the Qt runtime: libraries
resolved, catalogs found, panel rendered offscreen). Not covered by any
automated test: the thumb wheel through the daemon (only the remapper's unit
tests), a config saved in place (`IN_CLOSE_WRITE`), the udev rule and the
systemd unit (the test runs as root), a desktop session (X11/Wayland seeing
the virtual devices), and the real mouse.
