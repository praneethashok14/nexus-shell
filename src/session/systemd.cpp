#include "systemd.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QElapsedTimer>
#include <QThread>

namespace Systemd
{
static const QString kService = QStringLiteral("org.freedesktop.systemd1");
static const QString kPath = QStringLiteral("/org/freedesktop/systemd1");
static const QString kManager = QStringLiteral("org.freedesktop.systemd1.Manager");

static QDBusMessage call(const QString &method, const QVariantList &args, int timeout = 10000)
{
    auto msg = QDBusMessage::createMethodCall(kService, kPath, kManager, method);
    msg.setArguments(args);
    return QDBusConnection::sessionBus().call(msg, QDBus::Block, timeout);
}

bool available()
{
    if (qEnvironmentVariableIsSet("NEXUS_NO_SYSTEMD")) {
        return false;
    }
    // Is a systemd user manager reachable on this bus (it may be activatable)?
    auto reply = call(QStringLiteral("GetUnit"), {QStringLiteral("default.target")}, 3000);
    if (reply.type() == QDBusMessage::ReplyMessage) {
        return true;
    }
    return reply.errorName() == QLatin1String("org.freedesktop.systemd1.NoSuchUnit");
}

bool unitExists(const QString &unit)
{
    auto reply = call(QStringLiteral("GetUnitFileState"), {unit}, 3000);
    return reply.type() == QDBusMessage::ReplyMessage;
}

bool startUnit(const QString &unit)
{
    const auto reply = call(QStringLiteral("StartUnit"), {unit, QStringLiteral("replace")});
    if (reply.type() != QDBusMessage::ReplyMessage) {
        qWarning("startnexus: StartUnit %s failed: %s %s", qPrintable(unit), qPrintable(reply.errorName()), qPrintable(reply.errorMessage()));
        return false;
    }
    return true;
}

bool stopUnit(const QString &unit)
{
    return call(QStringLiteral("StopUnit"), {unit, QStringLiteral("replace")}).type() == QDBusMessage::ReplyMessage;
}

void resetFailed()
{
    call(QStringLiteral("ResetFailed"), {});
}

QMap<QString, QString> environment()
{
    QMap<QString, QString> env;
    auto msg = QDBusMessage::createMethodCall(kService, kPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    msg << kManager << QStringLiteral("Environment");
    auto reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return env;
    }
    const QStringList list = qdbus_cast<QStringList>(reply.arguments().at(0).value<QDBusVariant>().variant());
    for (const QString &a : list) {
        const int eq = a.indexOf(QLatin1Char('='));
        if (eq > 0) {
            env.insert(a.left(eq), a.mid(eq + 1));
        }
    }
    return env;
}

void setEnvironment(const QStringList &assignments)
{
    if (!assignments.isEmpty()) {
        call(QStringLiteral("SetEnvironment"), {assignments});
    }
}

void unsetEnvironment(const QStringList &names)
{
    if (!names.isEmpty()) {
        call(QStringLiteral("UnsetEnvironment"), {names});
    }
}

QString activeState(const QString &unit)
{
    auto reply = call(QStringLiteral("GetUnit"), {unit}, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        return QStringLiteral("inactive");
    }
    const auto path = reply.arguments().at(0).value<QDBusObjectPath>().path();
    auto msg = QDBusMessage::createMethodCall(kService, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    msg << QStringLiteral("org.freedesktop.systemd1.Unit") << QStringLiteral("ActiveState");
    auto r = QDBusConnection::sessionBus().call(msg, QDBus::Block, 3000);
    if (r.type() != QDBusMessage::ReplyMessage) {
        return QStringLiteral("unknown");
    }
    return r.arguments().at(0).value<QDBusVariant>().variant().toString();
}

bool waitStopped(const QString &unit, int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    for (;;) {
        const QString s = activeState(unit);
        if (s == QLatin1String("inactive") || s == QLatin1String("failed")) {
            return true;
        }
        if (t.elapsed() >= timeoutMs) {
            return false;
        }
        QThread::msleep(200);
    }
}
} // namespace Systemd
