# Delux Seeker driver

Button remapping for the Delux Seeker M618XSU wired vertical mouse: a
userspace daemon that turns the extra buttons and the thumb wheel into
keyboard shortcuts, media keys or system actions, plus a settings panel on
macOS.

| Platform | Directory | Status |
|----------|-----------|--------|
| macOS    | [`osx64/`](osx64/README.md) | daemon `seekerd`, Seeker Panel app, `.pkg` installer |
| Linux    | [`linux/`](linux/README.md) | daemon `seekerd` (tested end to end on fake mice), Seeker Panel (Qt 6); not yet run with the real mouse |

`common/` holds the portable core both platforms build: the config format
(parsing and line-preserving editing), structured messages and their
localization (shared catalogs in `common/resources`), and the drawing of the
mouse in the panels (thumb-side and finger-side views, drawn through the
`ICanvas` interface, implemented over AppKit and over Qt). Each platform
supplies its own key codes, catalogs and canvas on top.

The mouse drawings are vector data traced from the author's own photos
(`common/src/MouseViewsData.hpp`); the photos are not part of the
repository.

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

## License

MIT, see [`LICENSE`](LICENSE).

The Linux panel uses Qt 6, under the LGPLv3, linked dynamically: see
[`linux/README.md`](linux/README.md). The macOS build uses only Apple's
system frameworks.

## Disclaimer

This is an independent project. It is not affiliated with, endorsed by or
supported by Delux, Logitech or Apple; their names are used only to
describe the hardware this software works with and the conventions it
follows. All trademarks belong to their owners.
