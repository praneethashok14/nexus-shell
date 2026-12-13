#include "shellservice.h"
#include "config-nexus.h"
#include "hub.h"
#include "notifications.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>

ShellService::ShellService()
    : QObject(nullptr)
{
}

ShellService *ShellService::instance()
{
    static ShellService *s = new ShellService;
    return s;
}

ShellService *ShellService::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

QString ShellService::version() const
{
    return QStringLiteral(NEXUS_VERSION);
}

void ShellService::ToggleLauncher()
{
    Hub().openSearch();
}

void ShellService::ShowDashboard(const QString &section)
{
    Hub().openDashboard(section);
}

void ShellService::ToggleNotificationCenter()
{
    Q_EMIT toggleNotifications();
}

void ShellService::ToggleControlCenter()
{
    Q_EMIT toggleControlCenter();
}

void ShellService::ToggleCalendar()
{
    Q_EMIT toggleCalendar();
}

void ShellService::ShowOverview()
{
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                                              QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("invokeShortcut"));
    msg << QStringLiteral("Overview");
    QDBusConnection::sessionBus().asyncCall(msg);
}

void ShellService::SetDoNotDisturb(bool on)
{
    Notifications::instance()->setDnd(on);
}

bool ShellService::DoNotDisturb()
{
    return Notifications::instance()->dnd();
}

void ShellService::Quit()
{
    QCoreApplication::quit();
}
