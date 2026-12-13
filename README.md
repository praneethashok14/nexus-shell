# NEXUS Shell

A standalone Linux desktop environment built around [NEXUS](https://github.com/praneethashok14/nexus-hub).
KWin is the compositor and window manager; NEXUS owns the session, the panel, the desktop,
the launcher and the rest of the experience. It doesn't need Plasma Shell and it doesn't
replace your Plasma session: it's an extra **NEXUS** entry on the login screen.

**Status: 0.2.0.** A full desktop, designed around NEXUS:

- **Panel** on every screen: the NEXUS button and "Search or ask NEXUS" field (Nexus Search),
  workspaces with KWin's Overview, a taskbar with pinned and open apps (grouped, window
  lists, jump-list actions, drag files onto an app), NEXUS quick actions (Ask AI, Clipboard,
  NEXUS Drop), the app tray, a control centre, notifications and a clock with a calendar.
- **Control centre**: Ask NEXUS, Wi-Fi (network list), Bluetooth (paired devices), Do Not
  Disturb, airplane mode, power mode, volume and output, microphone, brightness, battery,
  and Lock / Sleep / Log out / Restart / Shut down.
- **Notifications**: NEXUS is the session's notification server, with popups, a
  notification centre grouped by app, history, actions, Do Not Disturb and per-app rules.
- **Desktop**: wallpaper or colour, files from `~/Desktop`, drops, and a NEXUS menu.
- **NEXUS Settings**: one app for the panel, desktop, notifications and workspaces, the
  NEXUS Hub features, and KDE's hardware pages.
- **Lock screen** in the NEXUS look, on top of KDE's screen locker (PAM, fingerprint).

Search, AI, Clipboard, Drop and the rest come from [NEXUS Hub](https://github.com/praneethashok14/nexus-hub),
so they work the same in the panel, the desktop menu, the control centre and the Dashboard.
See [docs/ROADMAP.md](docs/ROADMAP.md).

![NEXUS Shell 0.2.0](docs/screenshots/0.2-dark.png)

- Architecture and decisions: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- Trying it on CachyOS: [docs/TESTING.md](docs/TESTING.md)

## Build

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
tests/smoke-session.sh build/bin      # headless boot test (KWin virtual backend)
sudo cmake --install build
```

Needs Qt 6.6+, KDE Frameworks 6 (KConfig, KService, KIO, Solid, BluezQt, NetworkManagerQt),
PulseAudioQt, LayerShellQt, plasma-wayland-protocols, KWin 6, kscreenlocker, extra-cmake-modules.
Arch package: [aur/PKGBUILD](aur/PKGBUILD).

## Try it

```sh
startnexus --nested    # in a window inside your current desktop
nexus-settings         # NEXUS Settings
```

## License

MIT
