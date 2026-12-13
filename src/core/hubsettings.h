#pragma once
// Read-only view of NEXUS Hub's settings (Hub owns them; never written from here).
// The Hub keeps one JSON document in ~/.local/share/nexus/nexus.db, table
// `settings`, key 'app'. We open the file read-only and reload when it changes.
#include <QFileSystemWatcher>
#include <QJsonObject>
#include <QObject>
#include <QTimer>

class HubSettings : public QObject
{
    Q_OBJECT
public:
    static HubSettings *instance();

    QJsonObject app() const { return m_app; }
    QString theme() const;   // "system" | "light" | "dark"
    QString accent() const;  // "system" | "#rrggbb"
    QString density() const; // "comfortable" | "compact"
    static QString databasePath();

Q_SIGNALS:
    void changed();

private:
    explicit HubSettings(QObject *parent = nullptr);
    void reload();
    void rewatch();

    QJsonObject m_app;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QTimer m_poll;
};
