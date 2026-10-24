# seekerd for Linux — not started

Starting notes for the Linux port; nothing is implemented yet.

## Likely approach

- **Input**: evdev. The mouse shows up as its own `/dev/input/event*`
  nodes, found by VID/PID (`0x320F:0x2218` in wired mode) through
  `/sys/class/input` or libevdev (MIT license).
- **Remapping**: grab the mouse's nodes (`EVIOCGRAB`) and re-emit their
  events through a uinput virtual device, replacing the remapped buttons
  with key combinations or media keys.
- **Per-device by construction**: since the grab targets the Delux's own
  nodes, other mice are never touched — unlike macOS, where the event tap
  sees the events of every pointing device (see `osx64/README.md`).
- **Permissions**: a udev rule giving the user access to the mouse's event
  nodes and to `/dev/uinput`, rather than running as root.
- **Startup**: a systemd user service.

## Open question: sharing code with macOS

The config format and its parser (`osx64/src/config*`, `config_edit`,
`presets`, `message.hpp`) are meant to be shared, but they currently use
CoreGraphics types (`CGKeyCode`, `CGEventFlags`). Sharing them means first
moving that core into a portable directory with platform-neutral key types;
to be decided when the Linux work starts.
