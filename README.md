# Delux Seeker driver

Button remapping for the Delux Seeker M618XSU wired vertical mouse: a
userspace daemon that turns the extra buttons and the thumb wheel into
keyboard shortcuts, media keys or system actions, plus a settings panel on
macOS.

| Platform | Directory | Status |
|----------|-----------|--------|
| macOS    | [`osx64/`](osx64/README.md) | daemon `seekerd`, Seeker Panel app, `.pkg` installer |
| Linux    | [`linux/`](linux/README.md) | daemon `seekerd`, tested end to end on fake mice, not yet with the real one |

`common/` holds the portable core both platforms build: the config format
(parsing and line-preserving editing), structured messages and their
localization (shared catalogs in `common/resources`). Each platform supplies
its own key codes and its own catalogs on top.

`assets/` holds the photos and the 3D model of the mouse that the macOS
panel's visuals were drawn from.

## Build

```
cmake -S osx64 -B osx64/build -DCMAKE_BUILD_TYPE=Release   # or -S linux
cmake --build osx64/build
ctest --test-dir osx64/build
cmake --build osx64/build --target pkg   # macOS installer
```

Continuous integration (`.github/workflows/`) builds and tests each platform
when its directory or `common/` changes; the macOS job also publishes the
`.pkg` as a build artifact.
