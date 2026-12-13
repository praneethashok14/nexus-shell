#pragma once
#include <QMap>
#include <QString>
#include <QStringList>

// Minimal client for the systemd user manager (org.freedesktop.systemd1 on the session bus).
namespace Systemd
{
bool available();
bool unitExists(const QString &unit);
bool startUnit(const QString &unit);
bool stopUnit(const QString &unit);
void resetFailed();
QMap<QString, QString> environment();
void setEnvironment(const QStringList &assignments);
void unsetEnvironment(const QStringList &names);
QString activeState(const QString &unit);
// Waits (blocking) until the unit is inactive or failed; false on timeout.
bool waitStopped(const QString &unit, int timeoutMs);
}
