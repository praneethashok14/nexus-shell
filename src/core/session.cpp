#include "session.h"
#include "config-nexus.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>

Session::Session(QObject *parent)
    : QObject(parent)
{
}

static void callSession(const QString &method)
{
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.nexus.Session"), QStringLiteral("/Session"), QStringLiteral("org.nexus.Session"), method);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Session::lock()
{
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
                                              QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("Lock"));
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Session::logout()
{
    callSession(QStringLiteral("Logout"));
}

void Session::shutdown()
{
    callSession(QStringLiteral("Shutdown"));
}

void Session::reboot()
{
    callSession(QStringLiteral("Reboot"));
}

void Session::suspend()
{
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                              QStringLiteral("org.freedesktop.login1.Manager"), QStringLiteral("Suspend"));
    msg << true;
    QDBusConnection::systemBus().asyncCall(msg);
}

QString Session::version() const
{
    return QStringLiteral(NEXUS_VERSION);
}

QString Session::environment(const QString &name) const
{
    return qEnvironmentVariable(name.toLocal8Bit().constData());
}
