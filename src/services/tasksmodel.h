#pragma once
// The taskbar: pinned apps first (in the user's order), then running apps that
// aren't pinned. Windows are grouped by application.
#include <QAbstractListModel>
#include <QQmlEngine>

#include "apps.h"

class PlasmaWindow;

class TasksModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool showingDesktop READ showingDesktop WRITE setShowingDesktop NOTIFY showingDesktopChanged)
    Q_PROPERTY(QString activeTitle READ activeTitle NOTIFY activeChanged)

public:
    enum Roles {
        AppIdRole = Qt::UserRole + 1,
        NameRole,
        IconRole,       // theme icon name, or "image://window/<uuid>" for window-supplied icons
        PinnedRole,
        RunningRole,
        WindowCountRole,
        ActiveRole,
        MinimizedRole,
        AttentionRole,
        TitleRole,      // title of the most recent window
        ActionsRole,    // desktop file actions
    };
    explicit TasksModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool available() const;
    bool showingDesktop() const;
    void setShowingDesktop(bool show);
    QString activeTitle() const;

    // Left click: launch if not running, otherwise activate / minimise / cycle.
    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void newInstance(int row);
    Q_INVOKABLE void togglePinned(int row);
    Q_INVOKABLE void closeAll(int row);
    Q_INVOKABLE void movePinned(int from, int to);
    Q_INVOKABLE void runAction(int row, const QString &action);
    Q_INVOKABLE void launchWithUrls(int row, const QList<QUrl> &urls);
    // Windows of one entry, for the window list popup: [{uuid, title, active, minimized}]
    Q_INVOKABLE QVariantList windows(int row) const;
    Q_INVOKABLE void activateWindow(const QString &uuid);
    Q_INVOKABLE void minimizeWindow(const QString &uuid);
    Q_INVOKABLE void toggleMaximizeWindow(const QString &uuid);
    Q_INVOKABLE void closeWindow(const QString &uuid);
    Q_INVOKABLE void pin(const QString &desktopId);

Q_SIGNALS:
    void availableChanged();
    void showingDesktopChanged();
    void activeChanged();

private:
    struct Entry {
        QString key;      // desktop id, or "window:<appId>" for apps we couldn't match
        AppInfo app;
        bool pinned = false;
        QStringList windows; // uuids, oldest first
        QString lastActive;  // uuid
    };
    void rebuild();
    void savePinned();
    QStringList loadPinned() const;
    bool visibleWindow(PlasmaWindow *w) const;
    QString keyFor(PlasmaWindow *w) const;
    PlasmaWindow *bestWindow(const Entry &e) const;

    QList<Entry> m_entries;
    QStringList m_pinned;
    QHash<QString, QString> m_lastActivePerKey;
    QString m_activeUuid;
};
