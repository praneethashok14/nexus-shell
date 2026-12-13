#pragma once
// org.nexus.Shell on the session bus (/Shell). Used by KWin's Meta key binding
// and by other NEXUS processes.
#include <QObject>

class ShellService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nexus.Shell")
    Q_PROPERTY(QString version READ version)
public:
    explicit ShellService(QObject *parent = nullptr);
    QString version() const;

public Q_SLOTS:
    Q_SCRIPTABLE void ToggleLauncher();
    Q_SCRIPTABLE void ShowDashboard(const QString &section);
    Q_SCRIPTABLE void Quit();
};
