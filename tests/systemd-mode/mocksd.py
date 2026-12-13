# Stand-in for the systemd user manager, enough for startnexus' systemd mode.
import asyncio, os, signal, sys
from dbus_next.aio import MessageBus
from dbus_next.service import ServiceInterface, method, dbus_property
from dbus_next import PropertyAccess, DBusError, BusType

KWIN_ARGS = os.environ.get("MOCK_KWIN", "kwin_wayland_wrapper --xwayland --virtual --no-lockscreen --output-count 2 --width 1024 --height 640").split()
SHELL = ["nexus-shell"]
def log(*a): print("mocksd:", *a, flush=True)

class Unit(ServiceInterface):
    def __init__(self, name):
        super().__init__("org.freedesktop.systemd1.Unit"); self.uname = name; self.state = "inactive"; self.proc = None
    @dbus_property(access=PropertyAccess.READ)
    def ActiveState(self) -> "s": return self.state

class Manager(ServiceInterface):
    def __init__(self, bus):
        super().__init__("org.freedesktop.systemd1.Manager"); self.bus = bus
        self.env = dict(x.split("=", 1) for x in os.environ.get("MOCK_ENV", "").split(";") if "=" in x)
        self.units = {n: Unit(n) for n in ["default.target", "nexus-session.target", "nexus-kwin.service", "nexus-shell.service", "nexus-hub.service", "graphical-session.target"]}
        for n, u in self.units.items(): bus.export(self.path(n), u)
    def path(self, n): return "/org/freedesktop/systemd1/unit/" + n.replace(".", "_2e").replace("-", "_2d")
    def unit(self, n):
        if n not in self.units: raise DBusError("org.freedesktop.systemd1.NoSuchUnit", n)
        return self.units[n]
    @method()
    def GetUnit(self, name: "s") -> "o": self.unit(name); return self.path(name)
    @method()
    def GetUnitFileState(self, name: "s") -> "s": self.unit(name); return "static"
    @method()
    def ResetFailed(self):
        for u in self.units.values():
            if u.state == "failed": u.state = "inactive"
    @method()
    def SetEnvironment(self, a: "as"):
        for x in a: k, v = x.split("=", 1); self.env[k] = v
    @method()
    def UnsetEnvironment(self, a: "as"):
        for k in a: self.env.pop(k, None)
    @dbus_property(access=PropertyAccess.READ)
    def Environment(self) -> "as": return [f"{k}={v}" for k, v in self.env.items()]
    @method()
    def StartUnit(self, name: "s", mode: "s") -> "o":
        log("StartUnit", name, mode); self.unit(name)
        if name == "nexus-session.target":
            self.units[name].state = "active"; self.units["graphical-session.target"].state = "active"
            asyncio.get_event_loop().create_task(self.start_session())
        return "/org/freedesktop/systemd1/job/1"
    @method()
    def StopUnit(self, name: "s", mode: "s") -> "o":
        log("StopUnit", name); u = self.unit(name)
        if name in ("nexus-session.target", "graphical-session.target"):
            for n in ("nexus-shell.service", "nexus-hub.service", "nexus-kwin.service"): self.stop(self.units[n])
        self.stop(u); return "/org/freedesktop/systemd1/job/2"
    def stop(self, u):
        if u.proc and u.proc.returncode is None:
            u.state = "deactivating"; u.proc.terminate()
        elif u.state != "failed": u.state = "inactive"
    async def spawn(self, u, argv, env):
        u.state = "activating"; log("spawn", u.uname, " ".join(argv), "WAYLAND_DISPLAY" in env)
        u.proc = await asyncio.create_subprocess_exec(*argv, env=env, start_new_session=True)
        async def wait():
            rc = await u.proc.wait(); u.state = "inactive" if rc in (0, -15) else "failed"; log(u.uname, "exited", rc, u.state)
        asyncio.get_event_loop().create_task(wait())
    async def start_session(self):
        k = self.units["nexus-kwin.service"]
        if k.state != "active":
            env = dict(self.env)
            for v in os.environ.get("MOCK_UNSET", "WAYLAND_DISPLAY DISPLAY XAUTHORITY").split(): env.pop(v, None)
            await self.spawn(k, KWIN_ARGS, env)
            for _ in range(300):
                if k.state != "activating": return
                r = await self.bus.call_name_has_owner("org.kde.KWinWrapper") if hasattr(self.bus, "call_name_has_owner") else await has_owner(self.bus, "org.kde.KWinWrapper")
                if r: k.state = "active"; break
                await asyncio.sleep(0.1)
        await self.spawn(self.units["nexus-shell.service"], SHELL, dict(self.env))

async def has_owner(bus, name):
    from dbus_next import Message
    r = await bus.call(Message(destination="org.freedesktop.DBus", path="/org/freedesktop/DBus", interface="org.freedesktop.DBus", member="NameHasOwner", signature="s", body=[name]))
    return r.body[0]

async def main():
    bus = await MessageBus(bus_type=BusType.SESSION).connect()
    m = Manager(bus); bus.export("/org/freedesktop/systemd1", m)
    if os.environ.get("MOCK_STALE"):  # a KWin left running from an earlier session
        u = m.units["nexus-kwin.service"]
        await m.spawn(u, ["sh", "-c", "exec python3 " + os.path.dirname(os.path.abspath(__file__)) + "/holdname.py org.kde.KWin"], dict(os.environ)); u.state = "active"
        await asyncio.sleep(1)
    await bus.request_name("org.freedesktop.systemd1"); log("ready")
    await asyncio.get_event_loop().create_future()
asyncio.run(main())
