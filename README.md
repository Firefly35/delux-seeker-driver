# Delux Seeker driver

Button remapping for the Delux Seeker M618XSU wired vertical mouse: a
userspace daemon that turns the extra buttons and the thumb wheel into
keyboard shortcuts, media keys or system actions, plus a settings panel.

| Platform | Directory | Status |
|----------|-----------|--------|
| macOS    | [`osx64/`](osx64/README.md) | daemon `seekerd`, Seeker Panel app, `.pkg` installer |
| Linux    | [`linux/`](linux/README.md) | not started |

`assets/` holds the photos and the 3D model of the mouse that the macOS
panel's visuals were drawn from.

## macOS in short

```
cmake -S osx64 -B osx64/build -DCMAKE_BUILD_TYPE=Release
cmake --build osx64/build
ctest --test-dir osx64/build
cmake --build osx64/build --target pkg   # osx64/build/SeekerDriver-<version>.pkg
```

Continuous integration (`.github/workflows/macos.yml`) builds, tests and
packages the macOS version on every change under `osx64/`, and publishes the
`.pkg` as a build artifact.
