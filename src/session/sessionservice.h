#pragma once
#include <QObject>

// org.nexus.Session at /Session: ends the session cleanly.
class SessionService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nexus.Session")
public:
    enum class Action { Logout, Shutdown, Reboot };
    explicit SessionService(QObject *parent = nullptr);
    bool registerOnBus();

public Q_SLOTS:
    Q_SCRIPTABLE void Logout();
    Q_SCRIPTABLE void Shutdown();
    Q_SCRIPTABLE void Reboot();

Q_SIGNALS:
    void requested(SessionService::Action action);
};
