// startnexus: entry point of the NEXUS Wayland session.
//
//   startnexus                 run by the display manager (wayland-sessions/nexus.desktop)
//   startnexus --nested        try NEXUS in a window inside your current desktop
//   startnexus --components    internal: supervisor started by KWin in direct mode
//
// Systemd mode (default when the user manager and units are present):
//   nexus-session.target pulls nexus-kwin.service (kwin_wayland_wrapper, restarts
//   KWin on crashes), nexus-shell.service, nexus-hub.service and the reused KDE
//   services. startnexus waits until the user logs out or KWin gives up.
// Direct mode (no systemd user manager, or --nested):
//   startnexus execs kwin_wayland, which starts `startnexus --components`; that
//   process supervises the shell components and ends the session when it exits.
#include "config-nexus.h"
#include "environment.h"
#include "sessionservice.h"
#include "signals.h"
#include "supervisor.h"
#include "systemd.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusServiceWatcher>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <unistd.h>

static const QString kTarget = QStringLiteral("nexus-session.target");
static const QString kKWinUnit = QStringLiteral("nexus-kwin.service");
static const QString kWrapperName = QStringLiteral("org.kde.KWinWrapper");

static void logindAction(SessionService::Action action)
{
    if (action == SessionService::Action::Logout) {
        return;
    }
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                              QStringLiteral("org.freedesktop.login1.Manager"),
                                              action == SessionService::Action::Shutdown ? QStringLiteral("PowerOff") : QStringLiteral("Reboot"));
    msg << true; // interactive: polkit may ask
    QDBusConnection::systemBus().call(msg, QDBus::Block, 10000);
}

[[noreturn]] static void execOrDie(const QString &program, const QStringList &args)
{
    QList<QByteArray> store;
    store.reserve(args.size() + 1);
    store << program.toLocal8Bit();
    for (const QString &a : args) {
        store << a.toLocal8Bit();
    }
    std::vector<char *> argv;
    for (auto &b : store) {
        argv.push_back(b.data());
    }
    argv.push_back(nullptr);
    ::execvp(argv[0], argv.data());
    qCritical("startnexus: could not run %s: %s", qPrintable(program), strerror(errno));
    ::_exit(127);
}

static QString self()
{
    const QString p = QCoreApplication::applicationFilePath();
    return p.isEmpty() ? QStringLiteral(NEXUS_BINDIR "/startnexus") : p;
}

// ---------- systemd mode ----------
static int runSystemd(QCoreApplication &app)
{
    qputenv("NEXUS_SESSION_MODE", "systemd");
    // A display left behind in the user manager by an earlier session (Plasma,
    // X11, or a NEXUS session the display manager killed) makes KWin pick the
    // nested Wayland/X11 backend instead of the screen: it never draws and the
    // boot splash stays up. Clear them first; KWin's wrapper exports fresh ones.
    const QStringList displayVars{QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("DISPLAY"), QStringLiteral("XAUTHORITY")};
    for (const QString &v : displayVars) {
        qunsetenv(v.toLocal8Bit().constData());
    }
    // Everything from the login session goes to systemd, or KWin (a user service)
    // can't find its logind session and fails to open the GPU.
    QStringList names = NexusEnv::loginEnvironmentNames();
    for (const QString &n : NexusEnv::sessionVariables()) {
        if (!names.contains(n)) {
            names << n; // WAYLAND_DISPLAY etc.: removed again at logout
        }
    }
    const QMap<QString, QString> before = Systemd::environment();
    Systemd::unsetEnvironment(displayVars);
    if (!NexusEnv::sync(names, true)) {
        qWarning("startnexus: could not sync the environment to D-Bus/systemd");
    }
    qInfo("startnexus: systemd mode, session %s on seat %s, vt %s", qPrintable(qEnvironmentVariable("XDG_SESSION_ID", QStringLiteral("?"))),
          qPrintable(qEnvironmentVariable("XDG_SEAT", QStringLiteral("?"))), qPrintable(qEnvironmentVariable("XDG_VTNR", QStringLiteral("?"))));

    // Take org.nexus.Session before starting anything, so a second login can't
    // start a second set of units on the same user manager.
    SessionService service;
    if (!service.registerOnBus()) {
        qCritical("startnexus: a NEXUS session is already running for this user");
        return 1;
    }

    // The user manager outlives a session that was killed (it stays up while you
    // are logged in on a TTY, for example). Units left running from such a session
    // still hold the old session's screen: starting the target again would do
    // nothing, and KWin would never appear on this one. Stop them first.
    const QStringList units{kTarget, QStringLiteral("nexus-shell.service"), QStringLiteral("nexus-hub.service"), kKWinUnit};
    for (const QString &u : units) {
        const QString state = Systemd::activeState(u);
        if (state != QLatin1String("inactive") && state != QLatin1String("failed")) {
            qWarning("startnexus: %s is still %s from an earlier session; stopping it", qPrintable(u), qPrintable(state));
            Systemd::stopUnit(u);
        }
    }
    if (!Systemd::waitStopped(kKWinUnit, 15000)) {
        qCritical("startnexus: KWin from an earlier session does not stop; starting KWin directly instead");
        QDBusConnection::sessionBus().unregisterService(QStringLiteral("org.nexus.Session"));
        Systemd::unsetEnvironment({QStringLiteral("NEXUS_SESSION_MODE")});
        return -1;
    }
    Systemd::resetFailed();

    // An org.kde.KWin that is still on the bus now isn't ours; only a new owner counts.
    const QString kwinName = QStringLiteral("org.kde.KWin");
    auto *busIface = QDBusConnection::sessionBus().interface();
    const QString staleKWin = busIface->isServiceRegistered(kwinName) ? busIface->serviceOwner(kwinName).value() : QString();
    if (!staleKWin.isEmpty()) {
        qWarning("startnexus: org.kde.KWin is already taken by %s; waiting for our own KWin", qPrintable(staleKWin));
    }
    bool kwinUp = false;
    QDBusServiceWatcher kwinWatcher(kwinName, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange);
    QObject::connect(&kwinWatcher, &QDBusServiceWatcher::serviceOwnerChanged, &app, [&](const QString &, const QString &, const QString &newOwner) {
        if (!newOwner.isEmpty() && newOwner != staleKWin && !kwinUp) {
            qInfo("startnexus: KWin is up");
            kwinUp = true;
        }
    });

    if (!Systemd::startUnit(kTarget)) {
        qCritical("startnexus: could not start %s; trying without systemd", qPrintable(kTarget));
        // Graceful fallback: run the session in direct mode instead of failing.
        QDBusConnection::sessionBus().unregisterService(QStringLiteral("org.nexus.Session"));
        Systemd::unsetEnvironment({QStringLiteral("NEXUS_SESSION_MODE")});
        return -1;
    }

    SessionService::Action action = SessionService::Action::Logout;
    bool fallBack = false;
    auto giveUp = [&](const char *why) {
        qCritical("startnexus: %s (journalctl --user -b -u nexus-kwin); starting KWin directly instead", why);
        fallBack = true;
        app.quit();
    };
    // Only our own wrapper counts: a Plasma KWin that systemd stops because it
    // conflicts with nexus-kwin.service drops the same name.
    QString ourWrapper;
    QDBusServiceWatcher watcher(kWrapperName, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange);
    QObject::connect(&watcher, &QDBusServiceWatcher::serviceOwnerChanged, &app, [&](const QString &, const QString &oldOwner, const QString &newOwner) {
        if (!newOwner.isEmpty()) {
            ourWrapper = newOwner;
            return;
        }
        if (ourWrapper.isEmpty() || oldOwner != ourWrapper) {
            return;
        }
        if (!kwinUp) {
            giveUp("KWin's wrapper stopped before KWin came up");
            return;
        }
        qWarning("startnexus: KWin is gone; ending the session");
        app.quit();
    });
    if (busIface->isServiceRegistered(kWrapperName) && Systemd::activeState(kKWinUnit) == QLatin1String("active")) {
        ourWrapper = busIface->serviceOwner(kWrapperName).value();
    }
    QTimer kwinCheck;
    kwinCheck.setInterval(1000);
    QObject::connect(&kwinCheck, &QTimer::timeout, &app, [&] {
        if (kwinUp) {
            kwinCheck.stop();
        } else if (Systemd::activeState(kKWinUnit) == QLatin1String("failed")) {
            giveUp("nexus-kwin.service failed");
        }
    });
    kwinCheck.start();
    // Never leave the user on a black screen or the boot splash: if KWin isn't
    // running after 20 s, stop the units and start KWin directly.
    QTimer::singleShot(20000, &app, [&] {
        if (!kwinUp && !fallBack) {
            giveUp("KWin did not come up within 20 s");
        }
    });
    QObject::connect(&service, &SessionService::requested, &app, [&](SessionService::Action a) {
        action = a;
        app.quit();
    });
    UnixSignals sig;
    QObject::connect(&sig, &UnixSignals::terminate, &app, [&] {
        app.quit();
    });

    const int rc = app.exec();

    if (fallBack) {
        Systemd::stopUnit(kTarget);
        Systemd::stopUnit(kKWinUnit);
        // KWin must have let go of the screen before the direct start takes it.
        Systemd::waitStopped(kKWinUnit, 10000);
        Systemd::unsetEnvironment({QStringLiteral("NEXUS_SESSION_MODE")});
        Systemd::unsetEnvironment(displayVars);
        QDBusConnection::sessionBus().unregisterService(QStringLiteral("org.nexus.Session"));
        return -1;
    }
    qInfo("startnexus: stopping the session");
    Systemd::stopUnit(QStringLiteral("graphical-session.target"));
    Systemd::stopUnit(kTarget);
    Systemd::waitStopped(kKWinUnit, 15000);
    // Put the user manager's environment back the way we found it.
    QStringList restore, unset;
    for (const QString &n : names) {
        if (displayVars.contains(n)) {
            unset << n; // never put an old display back
        } else if (before.contains(n)) {
            restore << n + QLatin1Char('=') + before.value(n);
        } else {
            unset << n;
        }
    }
    Systemd::unsetEnvironment(unset);
    Systemd::setEnvironment(restore);
    logindAction(action);
    return rc;
}

// ---------- direct mode ----------
[[noreturn]] static void execKWin(bool nested, bool noHub, int width, int height, int outputs)
{
    QString kwin = QStandardPaths::findExecutable(QStringLiteral("kwin_wayland"));
    if (kwin.isEmpty()) {
        qCritical("startnexus: kwin_wayland is not installed (package kwin)");
        ::_exit(127);
    }
    QString components = self() + QStringLiteral(" --components");
    if (nested) {
        components += QStringLiteral(" --nested");
    }
    if (noHub) {
        components += QStringLiteral(" --no-hub");
    }
    QStringList args{QStringLiteral("--xwayland"), QStringLiteral("--exit-with-session"), components};
    if (!nested) {
        // On the real screen, even if a stale DISPLAY/WAYLAND_DISPLAY is around.
        args.prepend(QStringLiteral("--drm"));
        qunsetenv("WAYLAND_DISPLAY");
        qunsetenv("DISPLAY");
    }
    if (nested) {
        args << QStringLiteral("--no-lockscreen") << QStringLiteral("--width") << QString::number(width) << QStringLiteral("--height")
             << QString::number(height);
        if (outputs > 1) {
            args << QStringLiteral("--output-count") << QString::number(outputs);
        }
    }
    execOrDie(kwin, args);
}

static int runComponents(QCoreApplication &app, bool nested, bool noHub)
{
    qputenv("NEXUS_SESSION_MODE", nested ? "nested" : "direct");
    // KWin has now set WAYLAND_DISPLAY/DISPLAY for us; share them with D-Bus
    // activated services (portals, kwalletd, ...).
    NexusEnv::sync(NexusEnv::sessionVariables(), !nested && Systemd::available());

    SessionService service;
    if (!service.registerOnBus()) {
        qWarning("startnexus: org.nexus.Session is taken; log out from the panel won't work");
    }

    Supervisor sup;
    auto addIf = [&](const QString &name, const QString &program, const QStringList &args, bool critical = false) {
        if (program.isEmpty()) {
            qInfo("startnexus: %s not installed, skipping", qPrintable(name));
            return;
        }
        sup.add(Component{name, program, args, critical});
    };
    auto bus = QDBusConnection::sessionBus().interface();
    if (!bus->isServiceRegistered(QStringLiteral("org.kde.kded6"))) {
        addIf(QStringLiteral("kded6"), Supervisor::findHelper(QStringLiteral("kded6")), {});
    }
    if (!nested) {
        addIf(QStringLiteral("polkit agent"), Supervisor::findHelper(QStringLiteral("polkit-kde-authentication-agent-1")), {});
        addIf(QStringLiteral("power management"), Supervisor::findHelper(QStringLiteral("org_kde_powerdevil")), {});
    }
    addIf(QStringLiteral("nexus-shell"), Supervisor::findHelper(QStringLiteral("nexus-shell")), {}, true);
    if (!noHub) {
        addIf(QStringLiteral("NEXUS Hub"), QStandardPaths::findExecutable(QStringLiteral("nexus")), {QStringLiteral("--hidden")});
    }
    sup.startAll();

    SessionService::Action action = SessionService::Action::Logout;
    QObject::connect(&service, &SessionService::requested, &app, [&](SessionService::Action a) {
        action = a;
        app.quit();
    });
    UnixSignals sig;
    QObject::connect(&sig, &UnixSignals::terminate, &app, [&] {
        app.quit();
    });
    const int rc = app.exec();
    sup.stopAll();
    logindAction(action);
    return rc;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("startnexus"));
    app.setApplicationVersion(QStringLiteral(NEXUS_VERSION));
    qDBusRegisterMetaType<QMap<QString, QString>>();

    QCommandLineParser p;
    p.setApplicationDescription(QStringLiteral("Starts the NEXUS Wayland session (KWin + NEXUS Shell)."));
    p.addHelpOption();
    p.addVersionOption();
    QCommandLineOption nestedOpt(QStringLiteral("nested"), QStringLiteral("Run NEXUS in a window inside the current desktop, on a private D-Bus."));
    QCommandLineOption noSystemdOpt(QStringLiteral("no-systemd"), QStringLiteral("Supervise components directly instead of with systemd user units."));
    QCommandLineOption noHubOpt(QStringLiteral("no-hub"), QStringLiteral("Don't start NEXUS Hub."));
    QCommandLineOption sizeOpt(QStringLiteral("size"), QStringLiteral("Window size for --nested."), QStringLiteral("WxH"), QStringLiteral("1280x800"));
    QCommandLineOption outputsOpt(QStringLiteral("outputs"), QStringLiteral("Number of screens for --nested (multi-monitor testing)."), QStringLiteral("N"), QStringLiteral("1"));
    QCommandLineOption componentsOpt(QStringLiteral("components"), QStringLiteral("Internal: run the component supervisor."));
    componentsOpt.setFlags(QCommandLineOption::HiddenFromHelp);
    p.addOptions({nestedOpt, noSystemdOpt, noHubOpt, sizeOpt, outputsOpt, componentsOpt});
    p.process(app);

    const bool nested = p.isSet(nestedOpt);
    if (p.isSet(componentsOpt)) {
        return runComponents(app, nested, p.isSet(noHubOpt));
    }

    // A nested session gets its own bus so it can't fight the host desktop over
    // bus names (global shortcuts, notifications, the Hub's single instance).
    if (qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS") || (nested && !qEnvironmentVariableIsSet("NEXUS_PRIVATE_BUS"))) {
        if (QStandardPaths::findExecutable(QStringLiteral("dbus-run-session")).isEmpty()) {
            qCritical("startnexus: no D-Bus session bus and dbus-run-session is missing");
            return 1;
        }
        qputenv("NEXUS_PRIVATE_BUS", "1");
        execOrDie(QStringLiteral("dbus-run-session"), QStringList{QStringLiteral("--"), self()} + app.arguments().mid(1));
    }

    if (!nested && !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && qEnvironmentVariable("XDG_CURRENT_DESKTOP") == QLatin1String("NEXUS")) {
        qCritical("startnexus: already inside a NEXUS session. Use --nested to start another one in a window.");
        return 1;
    }

    NexusEnv::setup({nested});

    if (!nested && !p.isSet(noSystemdOpt) && Systemd::available() && Systemd::unitExists(kTarget)) {
        const int rc = runSystemd(app);
        if (rc != -1) {
            return rc;
        }
        qunsetenv("NEXUS_SESSION_MODE");
    }

    int w = 1280, h = 800;
    const auto parts = p.value(sizeOpt).split(QLatin1Char('x'));
    if (parts.size() == 2) {
        w = std::max(640, parts[0].toInt());
        h = std::max(480, parts[1].toInt());
    }
    execKWin(nested, p.isSet(noHubOpt), w, h, std::clamp(p.value(outputsOpt).toInt(), 1, 4));
}
