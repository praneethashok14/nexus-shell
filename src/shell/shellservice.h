#pragma once
// org.nexus.Shell on the session bus (/Shell). Used by KWin's Meta key binding,
// NEXUS Settings and other NEXUS processes. Also the QML singleton ShellBus,
// so the panels can react to these calls.
#include <QObject>
#include <QQmlEngine>

class ShellService : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ShellBus)
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.nexus.Shell")
    Q_PROPERTY(QString version READ version)
public:
    static ShellService *instance();
    static ShellService *create(QQmlEngine *, QJSEngine *);
    QString version() const;

public Q_SLOTS:
    Q_SCRIPTABLE void ToggleLauncher();
    Q_SCRIPTABLE void ShowDashboard(const QString &section);
    Q_SCRIPTABLE void ToggleNotificationCenter();
    Q_SCRIPTABLE void ToggleControlCenter();
    Q_SCRIPTABLE void ToggleCalendar();
    Q_SCRIPTABLE void ShowOverview();
    Q_SCRIPTABLE void SetDoNotDisturb(bool on);
    Q_SCRIPTABLE bool DoNotDisturb();
    Q_SCRIPTABLE void Quit();

Q_SIGNALS:
    void toggleNotifications();
    void toggleControlCenter();
    void toggleCalendar();

private:
    ShellService();
};
