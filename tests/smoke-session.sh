#!/bin/bash
# Headless smoke test: boots KWin (virtual backend, two screens) with the NEXUS
# component supervisor, checks that every screen gets a desktop and a panel,
# that org.nexus.Shell answers and that Logout ends the session.
#
#   tests/smoke-session.sh [bin-dir]      (default: build/bin)
set -u
BIN=$(realpath "${1:-build/bin}")
export PATH="$BIN:$PATH"
export LANG=C.UTF-8 KWIN_COMPOSE=Q QT_QUICK_BACKEND=software
export XDG_RUNTIME_DIR=$(mktemp -d); chmod 700 "$XDG_RUNTIME_DIR"
LOG=$(mktemp)
QDBUS=$(command -v qdbus6 || command -v qdbus || ls /usr/lib/qt6/bin/qdbus /usr/lib/*/qt6/bin/qdbus 2>/dev/null | head -1)
[ -n "$QDBUS" ] || { echo "qdbus not found"; exit 2; }

dbus-run-session -- bash -c "
  kwin_wayland --virtual --output-count 2 --width 1024 --height 640 --no-lockscreen \
    --exit-with-session 'startnexus --components --nested --no-hub' >'$LOG' 2>&1 &
  K=\$!
  for i in \$(seq 30); do $QDBUS org.nexus.Shell /Shell >/dev/null 2>&1 && break; sleep 0.5; done
  $QDBUS org.nexus.Shell /Shell org.freedesktop.DBus.Properties.Get org.nexus.Shell version || echo 'NO SHELL D-BUS' >>'$LOG'
  # Notification server: a notification is accepted and Do Not Disturb is visible as Inhibited.
  $QDBUS org.freedesktop.Notifications /org/freedesktop/Notifications org.freedesktop.Notifications.GetServerInformation | grep -q NEXUS \
    || echo 'NO NOTIFICATION SERVER' >>'$LOG'
  gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications --method org.freedesktop.Notifications.Notify smoke 0 '' 'Smoke test' hello '[]' '{}' 3000 | grep -q uint32 \
    || echo 'NOTIFY FAILED' >>'$LOG'
  $QDBUS org.nexus.Shell /Shell org.nexus.Shell.SetDoNotDisturb true
  [ \"\$($QDBUS org.freedesktop.Notifications /org/freedesktop/Notifications org.freedesktop.DBus.Properties.Get org.freedesktop.Notifications Inhibited)\" = true ] \
    || echo 'DND NOT INHIBITED' >>'$LOG'
  $QDBUS org.nexus.Shell /Shell org.nexus.Shell.SetDoNotDisturb false
  sleep 1
  $QDBUS org.nexus.Session /Session org.nexus.Session.Logout
  for i in \$(seq 20); do kill -0 \$K 2>/dev/null || break; sleep 0.5; done
  if kill -0 \$K 2>/dev/null; then echo 'SESSION DID NOT END' >>'$LOG'; kill \$K; fi
"
cat "$LOG"
fail=0
for what in "desktop on Virtual-0" "desktop on Virtual-1" "panel on Virtual-0" "panel on Virtual-1"; do
  grep -q "nexus-shell: $what" "$LOG" || { echo "FAIL: no $what"; fail=1; }
done
grep -q -E "NO SHELL D-BUS|NO NOTIFICATION SERVER|NOTIFY FAILED|DND NOT INHIBITED|SESSION DID NOT END|ReferenceError|TypeError" "$LOG" && { echo "FAIL: see log above"; fail=1; }
[ $fail = 0 ] && echo "PASS: NEXUS session boots on 2 screens and logs out cleanly"
exit $fail
