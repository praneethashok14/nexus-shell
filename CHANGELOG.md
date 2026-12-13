# Changelog

## 0.1.0 (unreleased)

First stage: a bootable NEXUS desktop session.

- `startnexus` session entry: systemd user units (`nexus-session.target`, KWin through
  `kwin_wayland_wrapper`, NEXUS Shell, NEXUS Hub, reused KDE services) or a built-in
  supervisor when systemd isn't available; `--nested` mode to try it in a window.
- `nexus-shell`: panel (NEXUS launcher button, clock; edge and size configurable) and desktop
  (wallpaper/colour, right-click menu) on every screen, restarted automatically if it crashes.
- NEXUS Core and NEXUS UI modules; theme follows NEXUS Hub's appearance settings.
- D-Bus: `org.nexus.Shell` (ToggleLauncher, ShowDashboard), `org.nexus.Session` (Logout, Shutdown, Reboot).
- Meta opens Nexus Search in a NEXUS session.
- Arch PKGBUILD, CI with a headless two-screen boot test.
