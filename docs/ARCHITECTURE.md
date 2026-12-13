# NEXUS Shell architecture

NEXUS Shell is a standalone Wayland desktop environment. **KWin** is the compositor
and window manager. **NEXUS** owns the session, the shell surfaces (panel, desktop,
notifications, overview, lock screen look), the configuration and the user experience.
Plasma Shell (`plasmashell`) is never started or required.

This document records what was found when inspecting the existing NEXUS projects,
what is reused, how the pieces fit together, and the plan for every later stage.

## 1. Principles

1. **Reuse before rebuilding.** NEXUS Hub already is the launcher, dashboard, notch,
   shelf and Drop. The shell hosts and drives it; it never grows a second launcher,
   AI engine, settings store or clipboard history.
2. **KWin does window management.** Workspaces, window rules, effects, multi-monitor,
   screen locking and global shortcuts stay in KWin. NEXUS talks to KWin through its
   supported Wayland protocols, D-Bus API and scripting/effects.
3. **Linux services do system work.** NetworkManager, PipeWire/WirePlumber, UPower,
   PowerDevil, BlueZ, polkit, logind, udisks and xdg-desktop-portal are used, not replaced.
4. **Never take over the user's desktop.** Installing NEXUS Shell adds a session to the
   login screen. It is never made the default, it never writes to the user's Plasma
   configuration on its own, and uninstalling it leaves Plasma exactly as it was.
5. **Always bootable.** Every stage ends with a session that starts, works and logs out.

## 2. What exists today (inspection, 13 Dec 2026)

### NEXUS Hub (`nexus-hub`, Tauri 2 + Svelte 5 + Rust, version 1.1.0 in the Mac clone)

One process (`nexus`) with several windows that share one SQLite database
(`~/.local/share/nexus/nexus.db`), one settings document, one AI backend:

| Hub part | How it's reached | Reused in NEXUS Shell as |
|---|---|---|
| Dashboard (home, chat, monitor, actions, clipboard, drop, automation, extensions, settings) | `nexus`, `nexus --section NAME` | **NEXUS Dashboard** (right-click on the launcher, desktop menu, `org.nexus.Shell.ShowDashboard`) |
| Nexus Search: apps, files, KDE settings pages, commands, AI, web, run command | `nexus --search` (Meta+Space) | **NEXUS Launcher** (panel button, Meta key, desktop menu) |
| Ask AI | `nexus --ask TEXT` | launcher and later the panel/notification actions |
| NEXUS Notch + Shelf (layer-shell surface `nexus-notch`, native GTK drag-out) | starts with the Hub | **NEXUS Notch / Shelf**, unchanged; layer-shell works the same on a NEXUS session |
| NEXUS Drop (LocalSend + AirDrop) | `nexus --drop FILES` | desktop file actions (stage 6) |
| Tray icon, single instance (D-Bus) | Tauri plugins | shown by the NEXUS tray (stage 4) |
| Design tokens | `src/app.css` | **NEXUS UI** theme (`src/core/theme.h`), kept identical by `tests/check-tokens.py` |
| Appearance settings (`theme`, `accent`, `density`) | `settings` table, key `app` | read (read-only) by `Nexus.Core` `HubSettings` so every surface follows the same theme |

Things in the Hub that assume Plasma and behave differently in a NEXUS session:

- **Klipper** (clipboard history over D-Bus) lives inside `plasmashell`. Without it the Hub
  already falls back to its own Wayland data-control history (`arboard`), so clipboard keeps working.
- **Notifications**: the Notch *watches* `org.freedesktop.Notifications.Notify` calls; it doesn't
  serve them. In a NEXUS session the server is NEXUS Notifications (stage 6), so the Notch keeps working.
- **Tray**: the Hub's tray icon needs a StatusNotifier host; until stage 4 the icon isn't visible
  (the Hub still runs and is reachable through the panel).
- **Meta+Space**: registered through `X-KDE-Shortcuts` + `/usr/share/kglobalaccel`. KWin runs
  kglobalaccel in-process, so this works without Plasma.
- **App launching**: apps started from Nexus Search are children of the Hub process. The
  `nexus-hub.service` unit uses `KillMode=process` so a Hub restart doesn't close them. A later
  Hub change should start apps in their own systemd scopes (like `Launcher::run` does here).
- The Hub has **no D-Bus API of its own** yet; NEXUS Shell drives it through its command line,
  which the single-instance plugin forwards to the running Hub. Proposed for stage 5: an
  `org.nexus.Hub` interface in the Hub (ShowSearch, ShowSection, Ask, Drop, appearance
  get/set) so the shell and NEXUS Settings don't depend on CLI flags or read the database.

### NEXUS Widgets (`nexus-widgets`, Plasma 6 plasmoids)

Four plasmoids (Search, Ask AI, Monitor, Clipboard) for **Plasma** users. They hand all work
to the Hub, which is exactly the model NEXUS Shell follows. They're not loaded in a NEXUS
session (that would need `libplasma` and a Plasma containment, i.e. a Plasma fork). Their
behaviour moves into native NEXUS Dashboard/panel components instead; the package stays as the
Plasma companion.

## 3. Process model

```
display manager (SDDM, ...)
└─ startnexus                      session entry (/usr/share/wayland-sessions/nexus.desktop)
   ├─ systemd mode (default)
   │  └─ systemd --user: nexus-session.target  (BindsTo graphical-session.target)
   │     ├─ nexus-kwin.service      kwin_wayland_wrapper --xwayland   (restarts KWin on crash)
   │     ├─ nexus-shell.service     nexus-shell  (panels, desktops; Restart=on-failure)
   │     ├─ nexus-hub.service       nexus --hidden (Search, Dashboard, Notch, Shelf, Drop)
   │     ├─ plasma-kded6.service    kded6 (StatusNotifierWatcher, kded modules)       ┐ reused
   │     ├─ plasma-polkit-agent.service, plasma-powerdevil.service                    │ KDE units,
   │     ├─ plasma-xdg-desktop-portal-kde.service, plasma-kwallet-pam.service          ┘ if installed
   │     └─ xdg-desktop-autostart.target (~/.config/autostart; OnlyShowIn=KDE entries skipped)
   └─ direct mode (no systemd user manager, "NEXUS (fallback)" session, or --nested)
      └─ exec kwin_wayland --xwayland --exit-with-session "startnexus --components"
         └─ startnexus --components  supervisor: kded6, polkit agent, powerdevil,
                                     nexus-shell, nexus --hidden (restart with back-off)
```

- **KWin crash**: in systemd mode `kwin_wayland_wrapper` keeps the Wayland socket and restarts
  KWin; clients reconnect because the session sets `QT_WAYLAND_RECONNECT=1`. If KWin crashes
  more than 10 times the wrapper exits, `startnexus` sees `org.kde.KWinWrapper` disappear and
  ends the session cleanly.
- **Shell crash**: systemd (or the supervisor) restarts `nexus-shell` after 0.5-4 s; windows
  and apps are untouched. After 5 failures in 2 minutes it stops retrying and the session stays
  up so open work isn't lost. Tested: SIGSEGV to `nexus-shell` → back in 0.5 s.
- **Hub crash**: restarted the same way; apps it launched keep running.
- **KWin never starts** (broken driver, missing package): after 45 s `startnexus` ends the
  session, so the user is back at the login screen instead of a black screen.
- **Logout** (`org.nexus.Session.Logout`, from the desktop menu or panel): `startnexus` stops
  `graphical-session.target`, waits for KWin to exit, restores the systemd user environment it
  changed and returns to the display manager. Shutdown/Reboot then ask logind.

## 4. Modules and repository layout

```
nexus-shell/
  src/core/     NEXUS Core   (C++ lib + QML module Nexus.Core)
                Config (~/.config/nexus/shellrc), HubSettings (read-only Hub settings),
                Theme (design tokens), Hub (drives NEXUS Hub), Launcher (starts apps in
                their own systemd scope), Session (lock/logout), icon provider.
  src/ui/       NEXUS UI     (QML module Nexus.UI): NxText, NxIcon, NxButton, NxSurface,
                NxMenu(+Item/Separator), NxToolTip, NxPopup, NxSwitch, NxSlider, NxTile,
                NxTextField, NxComboBox. All look comes from Theme tokens.
  src/services/ NEXUS Services (C++ + QML module Nexus.Services): windows + TasksModel
                (plasma-window-management), Apps (KService), TrayModel (SNI host + DBusMenu),
                Notifications (org.freedesktop.Notifications server), Audio (PulseAudioQt),
                Network (NetworkManagerQt), Bluetooth (BluezQt), Power (Solid/UPower,
                PowerDevil brightness, power-profiles-daemon), Workspaces (KWin D-Bus),
                Files (KIO).
  src/shell/    NEXUS Shell  (nexus-shell): one process, one panel + one desktop per screen,
                notification popups, D-Bus org.nexus.Shell (/Shell): ToggleLauncher,
                ShowDashboard, ToggleNotificationCenter, ToggleControlCenter, ToggleCalendar,
                ShowOverview, SetDoNotDisturb, DoNotDisturb, Quit.
  src/session/  startnexus:  environment, systemd/direct start, supervisor,
                D-Bus org.nexus.Session (/Session): Logout, Shutdown, Reboot.
  src/settings/ NEXUS Settings (nexus-settings): NEXUS, Panel, Desktop, Notifications,
                Workspaces, System (KDE modules), About. One window; `--page` switches it.
  data/lockscreen/ the NEXUS lock screen (a Plasma/Shell package with only a lock screen)
  data/         session files, systemd units, KWin permission .desktop, NEXUS-only defaults
  tests/        smoke-session.sh (headless boot on 2 screens + logout), check-tokens.py
  aur/          PKGBUILD + .SRCINFO
```

Plugins (later): shell components are QML modules loaded by `nexus-shell`; third-party
panel/desktop plugins will be QML packages under `~/.local/share/nexus/plugins/<id>/` with a
`metadata.json`, loaded by a `Nexus.Core` plugin registry. NEXUS Hub's own extension registry
stays the place for commands and search providers, so there is one extension system for
launcher features.

## 5. Session environment and configuration

`startnexus` sets, for this session only:

| Variable | Value | Why |
|---|---|---|
| `XDG_CURRENT_DESKTOP`, `XDG_SESSION_DESKTOP` | `NEXUS` | portals, autostart filtering, apps know where they run |
| `XDG_SESSION_TYPE` | `wayland` | |
| `XDG_CONFIG_DIRS` | `/usr/share/nexus/xdg:` + previous | NEXUS-only *defaults* (e.g. `kwinrc` Meta key → NEXUS launcher) that never override the user's own settings and never apply in Plasma |
| `QT_WAYLAND_RECONNECT` | `1` | survive KWin restarts |
| `QT_QPA_PLATFORMTHEME` | `kde` if plasma-integration is installed | KDE/Qt apps keep Breeze, colour scheme, file dialogs |
| `XDG_MENU_PREFIX` | `nexus-` (NEXUS ships `nexus-applications.menu`) | app menus for KService/kbuildsycoca, without needing plasma-workspace |
| `PLASMA_DEFAULT_SHELL` | `io.github.praneethashok14.nexus.desktop` | KDE's screen locker shows the NEXUS lock screen |
| `XKB_DEFAULT_*` | from systemd-localed | correct keyboard on first start |
| anything in `~/.config/nexus/environment` | `KEY=VALUE` lines | per-user tweaks |

Configuration files:

| File | Owner | Notes |
|---|---|---|
| `~/.config/nexus/shellrc` | NEXUS Shell + NEXUS Settings | panel (edge, size, items, pinned apps), desktop (wallpaper, colour, icons), clock, notifications (DND, per-app rules); watched live (`KConfigWatcher`) |
| `~/.local/share/nexus/notifications.json` | NEXUS Shell | notification history (last 200, transient ones excluded) |
| `~/.local/share/nexus/nexus.db` | NEXUS Hub | theme/accent/density read from here (read-only) |
| `~/.config/kwinrc`, `kglobalshortcutsrc`, `kxkbrc`, `kcminputrc`, `kscreen/` | KWin/KDE | **shared with Plasma** on purpose: KWin owns window behaviour, keyboard, displays. NEXUS Settings will edit them only when the user changes such a setting, and says so in the UI. |

Uninstalling removes only `/usr` files; `~/.config/nexus/` stays (user data is never deleted
by the package).

## 6. KWin integration

- **Shell surfaces** use `wlr-layer-shell` through LayerShellQt: desktop = background layer,
  panel = top layer with an exclusive zone, popups/OSDs = overlay layer. Each surface is bound
  to its `QScreen`; screens added at run time get surfaces automatically (`Instantiator` over
  `Qt.application.screens`).
- **Privileged protocols**: KWin only gives `org_kde_plasma_window_management` (task list,
  window previews), activation feedback, screencast etc. to programs whose `.desktop` file asks
  for them, matched on the absolute `Exec` path (`X-KDE-Wayland-Interfaces`, checked in
  KWin 6.6 `wayland_server.cpp`). `io.github.praneethashok14.nexus.shell.desktop` does that.
- **Meta key**: `[ModifierOnlyShortcuts] Meta=org.nexus.Shell,/Shell,org.nexus.Shell,ToggleLauncher`
  as a NEXUS-session default. Meta+Space keeps working through the Hub's own shortcut.
- **Workspaces**: virtual desktops through KWin's D-Bus `org.kde.KWin.VirtualDesktopManager`
  (switch, add, remove, rename). The **overview** is KWin's own Overview / Grid View effect,
  invoked through kglobalaccel (`/component/kwin invokeShortcut`), because only the compositor
  can draw live window thumbnails efficiently. A NEXUS-styled overview effect is a later option.
- **Window decorations**: Breeze if installed. A NEXUS decoration theme (Aurorae or KDecoration
  plugin) is a later, optional step.

## 7. Lock screen

The lock screen stays the **real** KDE screen locker (`kscreenlocker`, built into KWin):
authentication through PAM, the session is locked by KWin, and a crashing greeter can't
unlock anything. What NEXUS changes is only the greeter's QML:

- The greeter (`kscreenlocker_greet`) loads `lockscreenmainscript` from the Plasma/Shell
  package named in `plasmashellrc [Shell] ShellPackage`, defaulting to the environment variable
  `PLASMA_DEFAULT_SHELL` (`kscreenlocker/settings/shell_integration.cpp`, 6.6).
- NEXUS ships a minimal shell package `io.github.praneethashok14.nexus.desktop` that contains
  only `contents/lockscreen/LockScreen.qml` (NEXUS look, `X-Plasma-APIVersion` 2), and the
  NEXUS session sets `PLASMA_DEFAULT_SHELL` to it. Plasma sessions are unaffected.
- A `ShellPackage=` line in the user's own `~/.config/plasmashellrc` wins over the variable;
  then the Plasma look is shown (still secure).
- If that QML fails to load, the greeter falls back to Breeze's lock screen or its built-in
  fallback theme; it never fails open.
- Locking: `loginctl lock-session`, `org.freedesktop.ScreenSaver.Lock` (desktop menu → Lock),
  PowerDevil's idle/lid/suspend actions.

## 8. Components (0.2.0)

| Component | How | Built on |
|---|---|---|
| Taskbar | pinned + running apps grouped by app, window lists, app actions, pin/reorder, drop files on an app | `org_kde_plasma_window_management` (QtWaylandClient extension), KService |
| System tray | own StatusNotifierItem host + DBusMenu menus | `org.kde.StatusNotifierWatcher` (kded6) |
| Clock | locale formats, calendar popup | Qt `MonthGrid` |
| Control centre | Ask NEXUS, Wi-Fi list, Bluetooth devices, DND, airplane mode, power mode, volume/output/mic, brightness, battery, session buttons; "settings" links open the KDE module | NetworkManagerQt (passwords via plasma-nm's agent), BluezQt, PulseAudioQt (works with PipeWire), Solid + UPower, PowerDevil `org.kde.ScreenBrightness`, power-profiles-daemon |
| Notifications | `org.freedesktop.Notifications` server inside nexus-shell: popups (top layer, sized to content), centre grouped by app, history, per-app rules (show / only in centre / off), DND, actions, images, KDE `Inhibit`/`Inhibited` (the Hub Notch can read it) | freedesktop spec 1.2 |
| Desktop | wallpaper/colour, `~/Desktop` files on the first screen, drops copy into `~/Desktop`, drag out | Qt.labs.folderlistmodel, KIO |
| Workspaces | panel switcher + KWin Overview/Grid View | KWin |
| NEXUS Settings | NEXUS pages native; hardware pages open KDE's modules (`kcmshell6`) | KConfig, KPluginMetaData |
| Lock screen | NEXUS-styled greeter QML for KDE's screen locker | kscreenlocker |
| Not yet | OSDs for volume/brightness keys, logout confirmation dialog, NEXUS window decoration, Hub D-Bus API | |

## 9. Dependencies (Arch / CachyOS package names)

Runtime: `kwin`, `xorg-xwayland`, `qt6-base`, `qt6-declarative`, `qt6-wayland`, `qt6-svg`,
`layer-shell-qt`, `kconfig`, `kcoreaddons`, `kservice`, `kio`, `solid`, `kded`, `pulseaudio-qt`,
`networkmanager-qt`, `bluez-qt`, `kscreenlocker`, `libplasma` (only for the lock screen package
format), `dbus`, `systemd`, `xdg-desktop-portal-kde`, `polkit-kde-agent`, `powerdevil`, `nexus-hub`.
Optional: `plasma-integration`, `breeze`, `breeze-icons`, `plasma-nm`, `bluedevil`, `plasma-pa`,
`power-profiles-daemon`, `kscreen`, `systemsettings`, `konsole`, `dolphin`.
Build: `cmake`, `extra-cmake-modules`, `plasma-wayland-protocols`, `wayland`.

`plasma-workspace` (plasmashell) is **not** a dependency. All of the above are already present
on a CachyOS KDE install, so trying NEXUS Shell installs almost nothing new.

## 10. Verified so far and how

In an Ubuntu 26.04 container with Plasma 6.6.7 / Qt 6.10 / KF 6.24 (Arch's mirrors are
blocked from the build machine), headless:

- `startnexus --nested` boots KWin (X11-windowed backend, software rendering) with panel,
  desktop, clock and the desktop menu; the launcher button runs `nexus --search`.
- Theme follows NEXUS Hub's settings live (dark + accent switched while running).
- A normal Wayland app (foot) opens and is placed above the panel's exclusive zone.
- `tests/smoke-session.sh`: KWin virtual backend with 2 screens → a desktop and a panel on each,
  `org.nexus.Shell` answers, `org.nexus.Session.Logout` ends the session.
- Shell crash → restarted by the supervisor within 0.5 s.

0.2.0, same container (plasma-workspace installed only for the lock-screen package format):

- Taskbar with pinned + running apps (Konsole with 2 windows, foot), right-click menus as real popups.
- Notifications through `gdbus` (`Notify` with actions and markup): popup, centre grouped by
  app, Do Not Disturb sets `Inhibited`, the D-Bus test is part of `tests/smoke-session.sh`.
- Calendar, control centre (no NetworkManager/BlueZ/PulseAudio in the container, so those
  tiles show their "not available" state), workspace switcher reacting to a new KWin desktop.
- Desktop files from `~/Desktop`; NEXUS Settings, every page; a second `nexus-settings --page`
  switches the open window.
- `kscreenlocker_greet --testing` with `PLASMA_DEFAULT_SHELL` shows the NEXUS lock screen and a
  wrong password is rejected by PAM.

Not verified yet (needs real hardware / systemd user session, see TESTING.md): systemd mode
from SDDM, KWin restart recovery, real GPU/DRM, fractional scaling, hot-plugging monitors,
NEXUS Hub's Notch and Search windows inside a NEXUS session.
