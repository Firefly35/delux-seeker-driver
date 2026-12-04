# seekerd — macOS button remapping for the Delux Seeker M618XSU

A userspace agent that intercepts the buttons of the Delux Seeker M618XSU
wired mouse and remaps them to configurable actions, through a text
file or the Seeker Panel graphical app. No external dependency, no kext or
DriverKit — a CoreGraphics event tap is enough.

## Scope

Covered: wheel click, button 4 (rear thumb button), button 5 (front thumb
button), thumb wheel (horizontal scrolling). Available actions: keyboard
shortcut, media key, or macOS system shortcut (Mission Control, Exposé,
Show Desktop, previous/next desktop, Spotlight). Remapping is active only
while the mouse is plugged in (VID/PID `0x320F:0x2218` detection), and the
left/right clicks deliberately cannot be remapped.

Not covered: the configuration stored **inside** the mouse (internal
mapping, DPI steps). It goes through an
undocumented vendor protocol — the mouse exposes a 64-byte feature report
on its mouse interface and a vendor channel (usage page 0xFF1C) on its
keyboard interface. Reverse-engineering it would require USB captures of
the official Windows software. The DPI button is handled internally by the
mouse and never reaches the OS.

Known limitation: filtering is based on the device being present, not on
attributing each event to a device (there is no public API for that). If a
second 5-button mouse is plugged in alongside the Delux, its buttons 4/5
are remapped too.

## Settings panel

`build/SeekerPanel.app` shows the mouse with one callout per control. Click
a callout, or the part on the mouse, then pick an action in the right-hand
column: Mission Control, Exposé, desktop, desktop switching, Spotlight,
navigation, editing, media, or a custom action written in the config
syntax.

Every choice is applied immediately:
- the panel re-reads `~/.config/seekerd.conf`, so as not to overwrite a
  manual edit made in the meantime;
- it changes only the relevant line, keeping comments and other settings;
- it validates the result with seekerd's own parser, and writes nothing if
  the config is rejected (the error is shown in red);
- it writes the file atomically, then posts the Darwin notification
  `io.github.firefly35.seekerd.reload`.

seekerd then reloads its config without restarting. If the new config is
invalid, it keeps the previous mapping and says so in its log. The panel's
status bar shows whether seekerd is running.

Two visuals are available from the **Présentation** menu (the choice is
remembered):
- **3/4 views from photos (v3)**, the default: a thumb-side view and a
  finger-side view, toggled with the selector at the top left. The shapes
  are redrawn as vectors from two of Loïc's photos, one of them cut out on
  a white background for the finger side: silhouettes extracted
  automatically, details traced by hand on a grid
  (`../common/src/MouseViewsData.hpp`); the photos themselves are not in
  the repository. The drawing itself is shared with
  the Linux panel (`../common/src/MouseViews.cpp`, through the `ICanvas`
  interface) and drawn here by `panel/AppKitCanvas.mm`.
- **stylized (v1)**: the first drawing, made without any photo, kept
  unchanged.

Control mapping (confirmed by Loïc):
- the round disc at the end of the top ridge is the **DPI button**, handled
  by the mouse (greyed out);
- the small oval on the thumb-side flank is the **thumb wheel**;
- the two rectangular buttons are **front** (forward) and **rear** (back).

The glossy strip along the top, on the finger side, is the plastic frame
around the buttons, not a control: it is drawn without a callout.

The panel needs no permission. To install it:
`cp -R build/SeekerPanel.app /Applications/`.

## Languages

seekerd and the panel are localized in English (the reference language)
and French. The language follows the system preferences (System Settings →
General → Language & Region), with English as the fallback; the
`SEEKERD_LANG` environment variable forces one (`SEEKERD_LANG=en`).

Translations live in the standard Apple catalog format: the messages
shared with Linux in `../common/resources/<language>.lproj/Common.strings`,
the macOS ones in `resources/<language>.lproj/Localizable.strings`, merged
at build time. The core never builds sentences: it reports message keys with
their arguments (`../common/src/message.hpp`), and the portable
`../common/src/i18n.cpp` renders them; `src/i18n_macos.mm` only supplies
the system's preferred languages and the catalogs' location. Placeholders
are positional (`%1$@`, `%2$@`…), so a translation may reorder them.

To add a language, add a `<code>.lproj` copy of each `en.lproj`, translate
the values, and list the files in `LOCALE_FILES` (`CMakeLists.txt`) and in
`../common/CMakeLists.txt`. The `catalogs` test checks that every catalog
has the same keys and the same placeholders as the English one, and that
every key used in the code exists — and is used. Plain messages avoid plural
forms; a language needing CLDR plural rules would need plural support in
the portable reader (it does not read `.stringsdict`).

## Build and test

From this `osx64/` directory:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

The same steps run in GitHub Actions (`../.github/workflows/macos.yml`).

## Getting started

1. `cp seekerd.conf.example ~/.config/seekerd.conf`, then adjust it (the
   syntax is described in the file), or let Seeker Panel create it. Any
   invalid line is reported with its line number — nothing is silently
   ignored — and seekerd then runs without any mapping until the config is
   fixed and reloaded.
2. First run by hand from Terminal: `build/seekerd --verbose`.
   Without permission, seekerd requests Accessibility access itself: macOS
   shows its dialog and adds the entry under **System Settings → Privacy &
   Security → Accessibility**, with its switch off. No need for the "+"
   button. When launched from a terminal, the entry added is the terminal
   app (Terminal, iTerm…), not `seekerd`. Turn the switch on: seekerd
   starts as soon as access is granted.
   Pitfall: every rebuild changes the binary's ad hoc signature. macOS then
   no longer recognizes it, even though the switch stays on. Remove the
   entry ("−" button) and run again to request access anew.
3. Check in `--verbose` mode that each button press is logged with the
   right number, and that the thumb wheel direction matches
   `wheel_left`/`wheel_right` (swap them in the config if needed).
4. `seekerd --list-devices` lists the connected HID mice with their
   VID/PID — useful if the mouse is used over 2.4G/Bluetooth (a different
   USB identity than wired mode; adjust `vendor_id`/`product_id`).

## Installer (launch at login)

```
cmake --build build --target pkg    # → build/SeekerDriver-<version>.pkg
```

The package installs `seekerd` in `/usr/local/bin` with its catalogs in
`/usr/local/share/seekerd/locales`, Seeker Panel in `/Applications`, and
the login agent in `/Library/LaunchAgents` (seekerd then starts at every
user's login); it also starts seekerd right away for the logged-in user.
On first start, macOS asks for the Accessibility permission for
`/usr/local/bin/seekerd` itself; seekerd waits until it is granted. Logs go
to `/tmp/seekerd.log`.

To uninstall: `sudo /usr/local/share/seekerd/uninstall.sh` (each user's
`~/.config/seekerd.conf` is kept).

Each GitHub release carries this package, built by the CI
(`SeekerDriver-<version>.pkg`). It is neither signed with a Developer ID nor
notarized, so:
- macOS refuses to open it the first time, since Apple cannot check it:
  after that refusal, go to System Settings → Privacy & Security and click
  "Open Anyway" next to the message about the package, then confirm. Since
  macOS 15, right-click → Open no longer bypasses this check;
- the Accessibility permission is tied to the exact binary (ad hoc
  signature): after an upgrade, remove the old entry ("−") and grant it
  again. A Developer ID signature (paid Apple developer account) would
  remove both, and allow notarization.

Without the package, `sudo cmake --install build` installs seekerd and its
catalogs only; the agent is `launchd/io.github.firefly35.seekerd.plist`.
Without its catalogs, seekerd still runs but prints message keys followed
by their arguments.
