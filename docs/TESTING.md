# Trying NEXUS Shell on CachyOS

Nothing here replaces Plasma. NEXUS is an extra entry on the login screen; Plasma stays the default.

## 1. Build and install

```sh
cd nexus-shell/aur
makepkg -si        # needs nexus-hub installed (AUR) and pulls the KDE parts you already have
```

Or without a package, into `/usr` (uninstall with `sudo xargs rm < build/install_manifest.txt`):

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build && sudo cmake --install build
```

## 2. Try it in a window first (safe)

From your normal Plasma session:

```sh
startnexus --nested                 # 1280x800 window, own private D-Bus
startnexus --nested --outputs 2     # two "screens"
startnexus --nested --no-hub        # without starting a second NEXUS Hub
```

The nested session runs its own NEXUS Hub on a private bus. Quit the Hub in Plasma first if
you don't want two Hubs using the same database. Close the window or pick **Log Out** from the
desktop's right-click menu to end it.

## 3. Real session

Log out of Plasma; in SDDM pick **NEXUS** in the session menu (bottom left). Expect in 0.2.0:
the panel (NEXUS button and Search field, workspaces, taskbar, Ask AI / Clipboard / Drop, app
tray, control centre, notifications bell, clock with calendar), the desktop with your
`~/Desktop` files, notification popups, NEXUS Settings in the app menu, and the NEXUS lock
screen. Meta opens Nexus Search.

If it doesn't start, pick **NEXUS (fallback, no systemd)** to see whether the problem is in the
systemd units.

## 4. Logs

```sh
journalctl --user -b -u nexus-kwin -u nexus-shell -u nexus-hub   # systemd mode
journalctl --user -b -t startnexus
```

## 5. Checklist

- [ ] Session starts from SDDM and shows panel + desktop on every monitor
- [ ] Meta opens Nexus Search; the panel button too; right-click opens the Dashboard
- [ ] Notch appears at the top and Shelf drag-out still works
- [ ] Apps open, can be moved/resized/maximised; the panel isn't covered by maximised windows
- [ ] `pkill -SEGV nexus-shell` → panel comes back in about a second, apps stay open
- [ ] Lock (desktop menu) shows the KDE lock screen and unlocks with your password
- [ ] Log Out returns to SDDM; logging into Plasma afterwards looks exactly as before
- [ ] Two monitors / different scales: one panel per monitor, sharp text
- [ ] Taskbar: pinned apps start, open apps appear, clicking switches/minimises, right-click Pin/Unpin
- [ ] Tray icons (e.g. Steam, Discord, KDE Connect) show and their menus work
- [ ] Control centre: Wi-Fi list connects (asks for the password once), Bluetooth toggles, volume and brightness sliders work, battery shows on a laptop
- [ ] `notify-send hello world` pops up; the bell shows it afterwards; Do Not Disturb hides popups
- [ ] Workspaces: dots switch desktops; the grid button opens KWin's Overview
- [ ] NEXUS Settings: change panel position and wallpaper, the desktop updates right away
- [ ] Lock: the NEXUS lock screen appears and unlocks with your password (and fingerprint if set up)
