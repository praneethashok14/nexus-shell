#include "sessionservice.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>

SessionService::SessionService(QObject *parent)
    : QObject(parent)
{
}

bool SessionService::registerOnBus()
{
    auto bus = QDBusConnection::sessionBus();
    if (bus.interface()->registerService(QStringLiteral("org.nexus.Session"), QDBusConnectionInterface::DontQueueService).value()
        != QDBusConnectionInterface::ServiceRegistered) {
        return false;
    }
    return bus.registerObject(QStringLiteral("/Session"), this, QDBusConnection::ExportScriptableSlots);
}

void SessionService::Logout()
{
    Q_EMIT requested(Action::Logout);
}

void SessionService::Shutdown()
{
    Q_EMIT requested(Action::Shutdown);
}

void SessionService::Reboot()
{
    Q_EMIT requested(Action::Reboot);
}
