# NEXUS Shell

A standalone Linux desktop environment built around [NEXUS](https://github.com/praneethashok14/nexus-hub).
KWin is the compositor and window manager; NEXUS owns the session, the panel, the desktop,
the launcher and the rest of the experience. It doesn't need Plasma Shell and it doesn't
replace your Plasma session: it's an extra **NEXUS** entry on the login screen.

**Status: 0.1.1, stage 1 of 9.** Boots a working Wayland session with a NEXUS panel
(launcher button, clock), desktop (wallpaper, right-click menu) and NEXUS Hub (Search,
Dashboard, Notch, Shelf, Drop). See [docs/ROADMAP.md](docs/ROADMAP.md).

![NEXUS Shell 0.1.0, dark](docs/screenshots/stage1-dark.png)

- Architecture and decisions: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- Trying it on CachyOS: [docs/TESTING.md](docs/TESTING.md)

## Build

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
tests/smoke-session.sh build/bin      # headless boot test (KWin virtual backend)
sudo cmake --install build
```

Needs Qt 6.6+, KDE Frameworks 6 (KConfig), LayerShellQt, KWin 6, extra-cmake-modules.
Arch package: [aur/PKGBUILD](aur/PKGBUILD).

## Try it

```sh
startnexus --nested    # in a window inside your current desktop
```

## License

MIT
