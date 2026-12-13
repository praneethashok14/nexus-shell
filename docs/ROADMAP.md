# NEXUS Shell roadmap

Each stage ends with a session that boots, works and logs out.

| # | Stage | Status |
|---|---|---|
| 1 | Inspect NEXUS Hub and NEXUS Widgets, document architecture and dependencies | done (0.1.0) |
| 2 | Project structure: NEXUS Core, NEXUS UI, NEXUS Shell, session | done (0.1.0) |
| 3 | Minimal Wayland session on KWin (systemd + direct + nested modes, supervision) | done (0.1.0), systemd mode needs a test on CachyOS |
| 4 | Panel: launcher button, running apps, system tray, clock + calendar, network/audio/Bluetooth/battery indicators, panel position and size, per-screen panels | done (0.2.0) |
| 5 | NEXUS Launcher integration: Meta key, `org.nexus.Hub` D-Bus API in NEXUS Hub, Hub tray inside NEXUS | done through the Hub CLI (0.2.0); a Hub D-Bus API is still to do |
| 6 | Desktop (icons, wallpaper picker, file drops), Notifications (server, history, grouping, per-app, DND, actions), Workspaces (switcher, overview effect), OSDs, NEXUS lock screen look | done (0.2.0) except OSDs (volume/brightness keys show KDE's OSD if plasmashell isn't there: none yet) |
| 7 | NEXUS Settings app (native NEXUS pages + embedded KDE modules for hardware) | done (0.2.0); KDE modules open in their own window |
| 8 | Packaging polish: AUR release, default config, upgrade/uninstall checks | PKGBUILD 0.2.0 |
| 9 | Testing on CachyOS: startup, logout, crashes, multi-monitor, scaling, everyday use | |
