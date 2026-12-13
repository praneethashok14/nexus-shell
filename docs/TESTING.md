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

Log out of Plasma; in SDDM pick **NEXUS** in the session menu (bottom left). Expect in 0.1.0:
a panel with the NEXUS button (Nexus Search; right-click = Dashboard) and clock, the desktop
with its right-click menu (Search, Dashboard, Terminal, Home, Display Settings, Lock, Log Out),
the Notch from NEXUS Hub, Meta opens Nexus Search. Everything else from Plasma (task bar, tray,
notifications popups) is not there yet.

If it doesn't start, pick **NEXUS (fallback, no systemd)** to see whether the problem is in the
systemd units.

## 4. Logs

```sh
journalctl --user -b -u nexus-kwin -u nexus-shell -u nexus-hub   # systemd mode
journalctl --user -b -t startnexus
```

## 5. Checklist for this stage

- [ ] Session starts from SDDM and shows panel + desktop on every monitor
- [ ] Meta opens Nexus Search; the panel button too; right-click opens the Dashboard
- [ ] Notch appears at the top and Shelf drag-out still works
- [ ] Apps open, can be moved/resized/maximised; the panel isn't covered by maximised windows
- [ ] `pkill -SEGV nexus-shell` → panel comes back in about a second, apps stay open
- [ ] Lock (desktop menu) shows the KDE lock screen and unlocks with your password
- [ ] Log Out returns to SDDM; logging into Plasma afterwards looks exactly as before
- [ ] Two monitors / different scales: one panel per monitor, sharp text
