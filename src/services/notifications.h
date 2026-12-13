#pragma once
// NEXUS Notifications: the org.freedesktop.Notifications server of the session
// (spec 1.2 + KDE's Inhibit/Inhibited extension that NEXUS Hub's Notch reads),
// with history, per-app rules and Do Not Disturb.
#include <QAbstractListModel>
#include <QDBusContext>
#include <QDateTime>
#include <QImage>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QSet>
#include <QTimer>

struct Notification {
    uint id = 0;
    QString appName, appIcon, desktopEntry, summary, body, category;
    QStringList actions; // key, label, key, label...
    QImage image;
    QString imagePath;
    int urgency = 1; // 0 low, 1 normal, 2 critical
    bool resident = false, transient = false;
    QDateTime time;
    bool popup = true; // still showing as a popup
    bool read = false;
    int timeout = -1;
};

class NotificationServer;

class Notifications : public QAbstractListModel, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool dnd READ dnd WRITE setDnd NOTIFY dndChanged)
    Q_PROPERTY(int unread READ unread NOTIFY unreadChanged)
    Q_PROPERTY(bool serving READ serving CONSTANT)
    Q_PROPERTY(int popupCount READ popupCount NOTIFY popupCountChanged)
    Q_PROPERTY(QString dndReason READ dndReason NOTIFY dndChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1, AppNameRole, AppIconRole, DesktopEntryRole, SummaryRole, BodyRole, ImageRole,
        ActionsRole, UrgencyRole, TimeRole, PopupRole, ReadRole, TimeoutRole, GroupRole
    };
    static Notifications *instance();
    static Notifications *create(QQmlEngine *, QJSEngine *);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool dnd() const { return m_dnd || !m_inhibitors.isEmpty(); }
    void setDnd(bool on);
    QString dndReason() const;
    int unread() const;
    int popupCount() const;
    bool serving() const { return m_serving; }
    QImage image(uint id) const;

    Q_INVOKABLE void invokeAction(uint id, const QString &key);
    Q_INVOKABLE void activate(uint id); // the "default" action, or open the app
    Q_INVOKABLE void dismiss(uint id);   // remove from history
    Q_INVOKABLE void expirePopup(uint id); // popup timed out: keep in history
    Q_INVOKABLE void clearAll();
    Q_INVOKABLE void expireAllPopups();
    Q_INVOKABLE void clearApp(const QString &group);
    Q_INVOKABLE void markAllRead();
    // Per-app rules (shellrc [Notifications]): "show" | "quiet" (history only) | "off"
    Q_INVOKABLE QString appRule(const QString &group) const;
    Q_INVOKABLE void setAppRule(const QString &group, const QString &rule);
    Q_INVOKABLE QVariantList knownApps() const;
    Q_INVOKABLE QString groupName(const QString &group) const;

    // D-Bus (called by NotificationServer)
    uint notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body,
                const QStringList &actions, const QVariantMap &hints, int timeout, const QString &sender);
    void close(uint id, uint reason);
    uint inhibit(const QString &desktopEntry, const QString &reason);
    void unInhibit(uint cookie);

Q_SIGNALS:
    void dndChanged();
    void unreadChanged();
    void popupCountChanged();
    void notificationClosed(uint id, uint reason);
    void actionInvoked(uint id, const QString &key);
    void activationToken(uint id, const QString &token);
    void popupRequested(uint id);

private:
    Notifications();
    int rowOf(uint id) const;
    QString groupOf(const Notification &n) const;
    void save();
    void load();
    void rememberApp(const QString &group);
    QSet<QString> m_known;

    QList<Notification> m_items; // newest first
    uint m_nextId = 1;
    bool m_dnd = false;
    bool m_serving = false;
    QHash<uint, QString> m_inhibitors;
    uint m_nextCookie = 1;
    QTimer m_saveTimer;
};

class NotificationServer : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(bool Inhibited READ inhibited)
public:
    explicit NotificationServer(Notifications *model);
    bool inhibited() const { return m_model->dnd(); }

public Q_SLOTS:
    uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary, const QString &body,
                const QStringList &actions, const QVariantMap &hints, int expire_timeout);
    void CloseNotification(uint id);
    QStringList GetCapabilities();
    QString GetServerInformation(QString &vendor, QString &version, QString &spec_version);
    uint Inhibit(const QString &desktop_entry, const QString &reason, const QVariantMap &hints);
    void UnInhibit(uint cookie);

Q_SIGNALS:
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &action_key);
    void ActivationToken(uint id, const QString &activation_token);

private:
    Notifications *m_model;
};

class NotificationImageProvider : public QQuickImageProvider
{
public:
    NotificationImageProvider()
        : QQuickImageProvider(QQuickImageProvider::Image)
    {
    }
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
