#pragma once
// NEXUS Shell's own settings: ~/.config/nexus/shellrc (KConfig INI).
// Only shell-specific things live here (panel, desktop). Appearance (theme, accent,
// density) is owned by NEXUS Hub and read through HubSettings, so there is one
// source of truth for the look of every NEXUS surface.
#include <KConfigWatcher>
#include <KSharedConfig>
#include <QObject>
#include <QQmlEngine>

class ShellConfig : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Config)
    QML_SINGLETON

    Q_PROPERTY(QString panelEdge READ panelEdge NOTIFY changed)
    Q_PROPERTY(int panelSize READ panelSize NOTIFY changed)
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY changed)
    Q_PROPERTY(QString wallpaperColor READ wallpaperColor NOTIFY changed)
    Q_PROPERTY(bool showSeconds READ showSeconds NOTIFY changed)
    Q_PROPERTY(bool panelSearch READ panelSearch NOTIFY changed)
    Q_PROPERTY(bool panelWorkspaces READ panelWorkspaces NOTIFY changed)
    Q_PROPERTY(bool desktopIcons READ desktopIcons NOTIFY changed)

public:
    explicit ShellConfig(QObject *parent = nullptr);
    static ShellConfig *create(QQmlEngine *, QJSEngine *);
    static ShellConfig *instance();

    QString panelEdge() const;     // "bottom" | "top" | "left" | "right"
    int panelSize() const;         // logical pixels, 32-96
    QString wallpaper() const;     // file URL or empty
    QString wallpaperColor() const;
    bool showSeconds() const;
    bool panelSearch() const;      // show the "Search or ask NEXUS" field
    bool panelWorkspaces() const;  // workspace switcher in the panel
    bool desktopIcons() const;     // files of ~/Desktop on the desktop

    Q_INVOKABLE QVariant value(const QString &group, const QString &key, const QVariant &defaultValue = {}) const;
    Q_INVOKABLE QStringList list(const QString &group, const QString &key) const;
    Q_INVOKABLE void setList(const QString &group, const QString &key, const QStringList &value);
    Q_INVOKABLE void reset(const QString &group, const QString &key);

    Q_INVOKABLE void setValue(const QString &group, const QString &key, const QVariant &value);

Q_SIGNALS:
    void changed();

private:
    KSharedConfig::Ptr m_config;
    KConfigWatcher::Ptr m_watcher;
};
