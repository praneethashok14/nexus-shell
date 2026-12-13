# Changelog

## 0.2.2

- Fix: on a scaled screen (for example 125 % or 200 %) the Wi-Fi, volume and battery
  icons, and other icons placed in layouts, were drawn scale times too big and overflowed
  the panel. Icons now always take their set size.

## 0.2.1

- Fix: the NEXUS session from the login screen stayed on the boot splash. A display
  address left in the systemd user environment by an earlier session (`WAYLAND_DISPLAY`
  or `DISPLAY`) made KWin start as a nested window instead of on the screen. startnexus
  now clears those first, KWin is always started on the real screen (`--drm`), and they
  are never put back at logout.
- startnexus now waits for KWin itself (`org.kde.KWin`), not just its wrapper. If KWin
  isn't running after 20 seconds, it stops the units and starts KWin directly, so you
  get a desktop instead of a stuck splash.
- systemd start fixed at the root:
  - Units left running by an earlier session (the user manager stays up while you are
    logged in on a TTY) are stopped before the session starts. Before, the old KWin kept
    the old session's screen, starting the target again did nothing, and a stale
    `org.kde.KWin` on the bus looked like a running KWin.
  - Only our own KWin and wrapper count; a Plasma KWin being stopped no longer ends
    the session.
  - `org.nexus.Session` is taken before any unit starts.
  - `nexus-kwin.service` is `Type=dbus` (ready once the display is exported, so
    nexus-shell always finds it) and drops `WAYLAND_DISPLAY`/`DISPLAY`/`XAUTHORITY`
    from its own environment.
  - New test: `tests/systemd-mode/run.sh` runs startnexus against a stand-in systemd
    (normal start, leftover KWin, broken KWin).
- Tray icons are 16 px, the same visual size as the other panel icons.

## 0.2.0

The full desktop, built around NEXUS.

- Taskbar: pinned apps and open windows, grouped by app; click to switch/minimise, middle
  click for a new window, right-click for windows, the app's own actions, pin/unpin and
  reorder; drop files on an app to open them with it. Uses KWin's window-management protocol.
- App tray (StatusNotifierItem host with menus).
- Control centre: Ask NEXUS, Wi-Fi, Bluetooth, Do Not Disturb, airplane mode, power mode,
  volume/output/microphone, brightness, battery, session buttons.
- Notifications: NEXUS is the org.freedesktop.Notifications server (actions, images,
  markup, persistence, KDE's Inhibit API); popups, notification centre grouped by app,
  history kept in `~/.local/share/nexus/notifications.json`, Do Not Disturb, per-app rules.
- Workspaces: switcher in the panel, KWin's Overview and Grid View.
- Calendar from the clock.
- Desktop: files from `~/Desktop` (open, open with, trash, drag out, Send with NEXUS Drop),
  drops copy into `~/Desktop`, a NEXUS-first desktop menu.
- NEXUS Settings (`nexus-settings`): NEXUS, Panel, Desktop & wallpaper, Notifications,
  Workspaces, System (KDE modules), About.
- NEXUS lock screen look for KDE's screen locker, used only in NEXUS sessions.
- The new NEXUS logo everywhere (panel, settings, lock screen).
- D-Bus `org.nexus.Shell`: ToggleNotificationCenter, ToggleControlCenter, ToggleCalendar,
  ShowOverview, SetDoNotDisturb, DoNotDisturb.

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
