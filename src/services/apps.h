#pragma once
// Installed applications (.desktop files through KService), matching running
// windows to their application, and launching apps the KDE way (own systemd
// scope, startup feedback, xdg-activation).
#include <KService>
#include <QHash>
#include <QObject>
#include <QQmlEngine>

struct AppInfo {
    QString id;       // desktop file id without ".desktop", e.g. "org.kde.dolphin"
    QString name;
    QString icon;
    QString genericName;
    QStringList actions; // desktop actions: "name|label|icon"
    bool valid() const { return !id.isEmpty(); }
};

class Apps : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    static Apps *instance();
    static Apps *create(QQmlEngine *, QJSEngine *);
    Q_INVOKABLE QString nameFor(const QString &desktopId) const;
    Q_INVOKABLE QString iconFor(const QString &desktopId) const;

    AppInfo byId(const QString &desktopId) const;
    // Best match for a window (Wayland app_id or X11 class, plus its pid).
    AppInfo forWindow(const QString &appId, quint32 pid) const;

    bool launch(const QString &desktopId, const QList<QUrl> &urls = {});
    bool runAction(const QString &desktopId, const QString &action);

Q_SIGNALS:
    void databaseChanged();

private:
    Apps();
    static AppInfo info(const KService::Ptr &s);
    KService::Ptr resolve(const QString &appId, quint32 pid) const;
    mutable QHash<QString, QString> m_cache; // appId -> desktop id ("" = none)
};
