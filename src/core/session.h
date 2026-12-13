#pragma once
// Session actions for QML. Lock goes to the system lock screen (KWin's
// kscreenlocker); log out goes to startnexus (org.nexus.Session).
#include <QObject>
#include <QQmlEngine>

class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit Session(QObject *parent = nullptr);
    Q_PROPERTY(QString version READ version CONSTANT)
public:
    QString version() const;
    Q_INVOKABLE QString environment(const QString &name) const;
    Q_INVOKABLE void lock();
    Q_INVOKABLE void logout();
    Q_INVOKABLE void shutdown();
    Q_INVOKABLE void reboot();
    Q_INVOKABLE void suspend();
};
