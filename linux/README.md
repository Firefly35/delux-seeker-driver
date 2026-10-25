# seekerd for Linux — first version, not yet run on a Linux machine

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

## Build and test

From this `linux/` directory (needs CMake ≥ 3.20 and a C++20 compiler):

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

On a non-Linux machine, the same commands build and test the portable part
only (event translation, key resolution, shared core). CI:
`../.github/workflows/linux.yml`.

## Install

```
sudo cmake --install build
sudo udevadm control --reload && sudo udevadm trigger
sudo modprobe uinput
systemctl --user daemon-reload
systemctl --user enable --now seekerd
journalctl --user -u seekerd -f      # log
```

This installs `seekerd` in `/usr/local/bin` with its catalogs, the udev
rule in `/etc/udev/rules.d/70-seekerd.rules` (access to the mouse and to
`/dev/uinput` for the user at the seat, no root needed), `uinput` in
`/usr/local/lib/modules-load.d` (loaded at boot), and the systemd user unit.

`seekerd --list-devices` lists the mice with their VID/PID and node.

## Status

Built and tested on macOS: the event translation (`src/remapper.cpp`, exact
event sequences), the key tables and layout detection, the shared core.
Not yet compiled nor run on Linux: the evdev/uinput layer
(`src/evdev.cpp`) and the main loop (`src/main.cpp`). Their first build is
the Linux CI job, which also checks every hard-coded event code against the
kernel headers (`src/codes.hpp`). To check on a real machine: buttons and
thumb wheel remapped, pointer and scrolling unchanged, other mice
untouched, hotplug, reload, and the thumb wheel direction (`wheel_left` /
`wheel_right`, REL_HWHEEL > 0 assumed to be "right").
