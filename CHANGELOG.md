# Changelog

## 0.1.1

- Fix: the NEXUS session from the login screen ended right away. `nexus-session.target`
  refused to be started by `startnexus` (RefuseManualStart), and KWin as a user service
  didn't get the login session's `XDG_SESSION_ID`/`XDG_SEAT`, so it couldn't open the GPU.
  The whole login environment is now passed to systemd, like Plasma does.
- If the systemd start fails anyway, startnexus falls back to starting KWin directly
  instead of returning to the login screen, and logs why.

## 0.1.0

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
