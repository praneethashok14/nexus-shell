#include "environment.h"
#include "config-nexus.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTextStream>

namespace NexusEnv
{

static void setIfUnset(const char *name, const QByteArray &value)
{
    if (!qEnvironmentVariableIsSet(name)) {
        qputenv(name, value);
    }
}

static void prependPath(const char *name, const QString &dir, const QString &fallback)
{
    QStringList parts = qEnvironmentVariable(name, fallback).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    parts.removeAll(dir);
    parts.prepend(dir);
    qputenv(name, parts.join(QLatin1Char(':')).toUtf8());
}

static void keyboardFromLocale1()
{
    // Same as Plasma: take the system keyboard layout from systemd-localed so
    // the first KWin start (before any user setting) has the right layout.
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.locale1"), QStringLiteral("/org/freedesktop/locale1"),
                                              QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
    msg << QStringLiteral("org.freedesktop.locale1");
    const QDBusMessage reply = QDBusConnection::systemBus().call(msg, QDBus::Block, 2000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return;
    }
    QVariantMap props;
    reply.arguments().at(0).value<QDBusArgument>() >> props;
    auto set = [&props](const char *var, const char *key) {
        const QString v = props.value(QLatin1String(key)).toString();
        if (!v.isEmpty()) {
            setIfUnset(var, v.toUtf8());
        }
    };
    set("XKB_DEFAULT_MODEL", "X11Model");
    set("XKB_DEFAULT_LAYOUT", "X11Layout");
    set("XKB_DEFAULT_VARIANT", "X11Variant");
    set("XKB_DEFAULT_OPTIONS", "X11Options");
}

static void userEnvironmentFile()
{
    // ~/.config/nexus/environment: KEY=VALUE lines for this session only.
    QFile f(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/nexus/environment"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        QString value = line.mid(eq + 1).trimmed();
        if (value.size() >= 2 && (value.startsWith(QLatin1Char('"')) && value.endsWith(QLatin1Char('"')))) {
            value = value.mid(1, value.size() - 2);
        }
        qputenv(line.left(eq).trimmed().toUtf8(), value.toUtf8());
    }
}

static bool hasPlatformTheme(const QString &file)
{
    return QFileInfo::exists(QLibraryInfo::path(QLibraryInfo::PluginsPath) + QStringLiteral("/platformthemes/") + file);
}

void setup(const Options &opts)
{
    qputenv("XDG_CURRENT_DESKTOP", "NEXUS");
    qputenv("XDG_SESSION_DESKTOP", "NEXUS");
    qputenv("DESKTOP_SESSION", "nexus");
    qputenv("XDG_SESSION_TYPE", "wayland");
    qputenv("NEXUS_SESSION", "1");
    // Clients reconnect if KWin restarts (kwin_wayland_wrapper keeps the socket).
    qputenv("QT_WAYLAND_RECONNECT", "1");
    // NEXUS-only defaults (kwinrc Meta key, portals, ...) without touching ~/.config.
    prependPath("XDG_CONFIG_DIRS", QStringLiteral(NEXUS_XDG_DIR), QStringLiteral("/etc/xdg"));

    // KDE/Qt apps keep their normal look (Breeze, colour scheme, file dialogs)
    // through plasma-integration when it is installed; we don't require it.
    if (hasPlatformTheme(QStringLiteral("KDEPlasmaPlatformTheme6.so"))) {
        setIfUnset("QT_QPA_PLATFORMTHEME", "kde");
    }
    // Application menu used by KService/kbuildsycoca (taskbar, KWin's permission
    // checks, NEXUS Hub's app list): NEXUS ships its own, see data/menus.
    qputenv("XDG_MENU_PREFIX", "nexus-");
    // KDE's screen locker takes its look from this "shell package" (NEXUS ships
    // one with only a lock screen). Plasma sessions don't see this variable.
    qputenv("PLASMA_DEFAULT_SHELL", "io.github.praneethashok14.nexus.desktop");
    setIfUnset("_JAVA_AWT_WM_NONREPARENTING", "1");
    setIfUnset("MOZ_ENABLE_WAYLAND", "1");
    setIfUnset("ELECTRON_OZONE_PLATFORM_HINT", "auto");

    if (!opts.nested) {
        keyboardFromLocale1();
    }
    userEnvironmentFile();
}

QStringList sessionVariables()
{
    return {QStringLiteral("XDG_CURRENT_DESKTOP"), QStringLiteral("XDG_SESSION_DESKTOP"), QStringLiteral("DESKTOP_SESSION"),
            QStringLiteral("XDG_SESSION_TYPE"),    QStringLiteral("XDG_CONFIG_DIRS"),     QStringLiteral("XDG_MENU_PREFIX"),
            QStringLiteral("QT_QPA_PLATFORMTHEME"), QStringLiteral("QT_WAYLAND_RECONNECT"), QStringLiteral("NEXUS_SESSION"),
            QStringLiteral("NEXUS_SESSION_MODE"), QStringLiteral("XKB_DEFAULT_MODEL"),   QStringLiteral("XKB_DEFAULT_LAYOUT"),
            QStringLiteral("XKB_DEFAULT_VARIANT"), QStringLiteral("XKB_DEFAULT_OPTIONS"), QStringLiteral("_JAVA_AWT_WM_NONREPARENTING"),
            QStringLiteral("MOZ_ENABLE_WAYLAND"),  QStringLiteral("ELECTRON_OZONE_PLATFORM_HINT"), QStringLiteral("WAYLAND_DISPLAY"),
            QStringLiteral("DISPLAY"),             QStringLiteral("XAUTHORITY"),          QStringLiteral("PLASMA_DEFAULT_SHELL")};
}

QStringList loginEnvironmentNames()
{
    static const QStringList skip{QStringLiteral("_"), QStringLiteral("SHLVL"), QStringLiteral("PWD"), QStringLiteral("OLDPWD"),
                                  QStringLiteral("NOTIFY_SOCKET"), QStringLiteral("INVOCATION_ID"), QStringLiteral("JOURNAL_STREAM"),
                                  QStringLiteral("MANAGERPID"), QStringLiteral("LISTEN_PID"), QStringLiteral("LISTEN_FDS"),
                                  QStringLiteral("LISTEN_FDNAMES"), QStringLiteral("SYSTEMD_EXEC_PID"), QStringLiteral("NEXUS_PRIVATE_BUS")};
    QStringList names;
    const auto keys = QProcessEnvironment::systemEnvironment().keys();
    for (const QString &k : keys) {
        if (!skip.contains(k) && !k.startsWith(QLatin1String("BASH_FUNC_"))) {
            names << k;
        }
    }
    return names;
}

bool sync(const QStringList &names, bool systemd)
{
    QMap<QString, QString> env;
    QStringList assignments;
    const auto sys = QProcessEnvironment::systemEnvironment();
    for (const QString &n : names) {
        if (sys.contains(n)) {
            env.insert(n, sys.value(n));
            assignments << n + QLatin1Char('=') + sys.value(n);
        }
    }
    auto bus = QDBusConnection::sessionBus();
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                              QStringLiteral("org.freedesktop.DBus"), QStringLiteral("UpdateActivationEnvironment"));
    msg << QVariant::fromValue(env);
    bool ok = bus.call(msg, QDBus::Block, 5000).type() == QDBusMessage::ReplyMessage;
    if (systemd) {
        auto s = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.systemd1"), QStringLiteral("/org/freedesktop/systemd1"),
                                                QStringLiteral("org.freedesktop.systemd1.Manager"), QStringLiteral("SetEnvironment"));
        s << assignments;
        ok = bus.call(s, QDBus::Block, 5000).type() == QDBusMessage::ReplyMessage && ok;
    }
    return ok;
}

void unsetSystemd(const QStringList &names)
{
    auto s = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.systemd1"), QStringLiteral("/org/freedesktop/systemd1"),
                                            QStringLiteral("org.freedesktop.systemd1.Manager"), QStringLiteral("UnsetEnvironment"));
    s << names;
    QDBusConnection::sessionBus().call(s, QDBus::Block, 5000);
}

} // namespace NexusEnv
