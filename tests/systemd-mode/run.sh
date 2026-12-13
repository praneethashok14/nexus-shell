#!/bin/bash
# Runs startnexus in systemd mode against a stand-in systemd user manager (mocksd.py,
# needs the dbus-next Python package) inside a build container where everything is installed.
#   run.sh normal | stale | broken
export MOCKDIR=$(dirname "$(realpath "$0")")
[ -d /deps ] && export PYTHONPATH=$(ls /deps/*.whl)
export LANG=C.UTF-8 KWIN_COMPOSE=Q QT_QUICK_BACKEND=software XDG_RUNTIME_DIR=/tmp/xdg; mkdir -m700 -p $XDG_RUNTIME_DIR
dbus-run-session -- bash -c '
  export MOCK_ENV="WAYLAND_DISPLAY=wayland-old;DISPLAY=:9"
  case '$1' in stale) export MOCK_STALE=1;; broken) export MOCK_KWIN="false";; esac
  python3 $MOCKDIR/mocksd.py > /tmp/mock.log 2>&1 &
  sleep 2; [ '$1' = stale ] && sleep 2
  export XDG_SESSION_ID=7 XDG_VTNR=2
  timeout 60 startnexus --no-hub > /tmp/sn.log 2>&1 &
  S=$!
  for i in $(seq 40); do qdbus6 org.nexus.Shell /Shell >/dev/null 2>&1 && break; sleep 0.5; done
  qdbus6 org.nexus.Shell /Shell >/dev/null 2>&1 && echo "SHELL UP" || echo "NO SHELL"
  qdbus6 org.nexus.Session /Session org.nexus.Session.Logout 2>&1
  wait $S; echo "startnexus exit $?"
'
echo "--- startnexus"; grep -E "startnexus|kwin_wayland" /tmp/sn.log | cut -c1-200 | head -20
echo "--- mock"; cat /tmp/mock.log | cut -c1-200
