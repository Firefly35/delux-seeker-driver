# seekerd for Linux — first version, not yet run with the real mouse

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

Built and tested on Linux (Ubuntu 24.04 aarch64, GCC 13, in a Colima VM):
unit tests, the hard-coded event codes checked against the kernel headers
(`src/codes.hpp`), and the end-to-end test above, on fake mice.
Not covered by any test: the thumb wheel through the daemon (only the
remapper's unit tests), a config saved in place (`IN_CLOSE_WRITE`), the
udev rule and the systemd unit (the test runs as root), a desktop session
(X11/Wayland seeing the virtual devices), and the real Delux. To check on a
real machine: the buttons and the thumb wheel direction (`wheel_left` /
`wheel_right`, REL_HWHEEL > 0 assumed to be "right"), scrolling unchanged,
seekerd started as a user by systemd without root.
