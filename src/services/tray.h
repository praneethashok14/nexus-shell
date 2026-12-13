#pragma once
// System tray: a StatusNotifierItem host. The watcher (org.kde.StatusNotifierWatcher)
// is the kded6 module that Plasma uses too; NEXUS starts kded6 in its session.
// Menus come over com.canonical.dbusmenu.
#include <QAbstractListModel>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QImage>
#include <QQmlEngine>
#include <QQuickImageProvider>

struct TrayItem {
    QString key;      // service + path
    QString service;
    QString path;
    QString id, title, status, category;
    QString iconName, attentionIconName, overlayIconName, iconThemePath;
    QImage icon, attentionIcon;
    QString tooltipTitle, tooltipText;
    QString menuPath;
    bool itemIsMenu = false;
    int iconSerial = 0;
};

class TrayModel : public QAbstractListModel, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool watcherAvailable READ watcherAvailable NOTIFY watcherAvailableChanged)
public:
    enum Roles { KeyRole = Qt::UserRole + 1, IdRole, TitleRole, StatusRole, IconRole, TooltipRole, HasMenuRole, CategoryRole };
    explicit TrayModel(QObject *parent = nullptr);
    static TrayModel *self();
    static TrayModel *create(QQmlEngine *, QJSEngine *);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool watcherAvailable() const { return m_watcherAvailable; }

    QImage iconImage(const QString &key) const;

    Q_INVOKABLE void activate(const QString &key, int x, int y);
    Q_INVOKABLE void secondaryActivate(const QString &key, int x, int y);
    Q_INVOKABLE void scroll(const QString &key, int delta, bool horizontal);
    // Returns false if the item has no D-Bus menu; then ContextMenu() was called.
    Q_INVOKABLE bool hasMenu(const QString &key) const;
    Q_INVOKABLE void contextMenu(const QString &key, int x, int y);
    // DBusMenu: [{id, label, icon, enabled, visible, checkable, checked, separator, children:[...]}]
    Q_INVOKABLE QVariantList menu(const QString &key, int parentId = 0);
    Q_INVOKABLE void menuEvent(const QString &key, int id);

Q_SIGNALS:
    void watcherAvailableChanged();

private Q_SLOTS:
    void addItem(const QString &serviceAndPath);
    void removeItem(const QString &serviceAndPath);
    void refreshSender();

private:
    void connectWatcher();
    void refresh(const QString &key);
    int rowOf(const QString &key) const;

    QList<TrayItem> m_items;
    QDBusServiceWatcher *m_watcher = nullptr;
    QString m_hostName;
    bool m_watcherAvailable = false;
};

class TrayIconProvider : public QQuickImageProvider
{
public:
    TrayIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Image)
    {
    }
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
