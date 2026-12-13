#include "notifications.h"
#include "config-nexus.h"
#include "apps.h"
#include "config.h"
#include "windows.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

static constexpr int kMaxHistory = 200;

enum CloseReason { Expired = 1, Dismissed = 2, ClosedByCall = 3 };

static KConfigGroup rulesGroup()
{
    return KSharedConfig::openConfig(QStringLiteral("nexus/shellrc"), KConfig::NoGlobals)->group(QStringLiteral("Notifications"));
}

static QString historyPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/nexus/notifications.json");
}

Notifications *Notifications::instance()
{
    static Notifications *s = new Notifications;
    return s;
}

Notifications *Notifications::create(QQmlEngine *, QJSEngine *)
{
    auto *n = instance();
    QJSEngine::setObjectOwnership(n, QJSEngine::CppOwnership);
    return n;
}

Notifications::Notifications()
{
    connect(this, &QAbstractItemModel::rowsInserted, this, &Notifications::popupCountChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &Notifications::popupCountChanged);
    connect(this, &QAbstractItemModel::dataChanged, this, &Notifications::popupCountChanged);
    m_dnd = rulesGroup().readEntry("DoNotDisturb", false);
    connect(ShellConfig::instance(), &ShellConfig::changed, this, [this] {
        const bool d = rulesGroup().readEntry("DoNotDisturb", false);
        if (d != m_dnd) {
            setDnd(d);
        }
    });
    load();
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(2000);
    connect(&m_saveTimer, &QTimer::timeout, this, &Notifications::save);

    auto bus = QDBusConnection::sessionBus();
    auto *server = new NotificationServer(this);
    if (bus.interface()->registerService(QStringLiteral("org.freedesktop.Notifications"), QDBusConnectionInterface::DontQueueService).value()
        == QDBusConnectionInterface::ServiceRegistered) {
        bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"), server,
                           QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals | QDBusConnection::ExportAllProperties);
        m_serving = true;
    } else {
        qWarning("nexus-shell: another notification server is running; NEXUS Notifications only shows history");
    }
}

int Notifications::rowOf(uint id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].id == id) {
            return i;
        }
    }
    return -1;
}

QString Notifications::groupOf(const Notification &n) const
{
    return n.desktopEntry.isEmpty() ? n.appName : n.desktopEntry;
}

static QImage decodeImageData(const QDBusArgument &arg)
{
    // (iiibiiay): width, height, rowstride, has_alpha, bits_per_sample, channels, data
    int w = 0, h = 0, stride = 0, bps = 0, channels = 0;
    bool alpha = false;
    QByteArray data;
    arg.beginStructure();
    arg >> w >> h >> stride >> alpha >> bps >> channels >> data;
    arg.endStructure();
    if (w <= 0 || h <= 0 || bps != 8 || (channels != 3 && channels != 4) || data.size() < stride * (h - 1) + w * channels) {
        return {};
    }
    QImage img(reinterpret_cast<const uchar *>(data.constData()), w, h, stride, alpha ? QImage::Format_RGBA8888 : QImage::Format_RGB888);
    return img.copy();
}

uint Notifications::notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary, const QString &body,
                           const QStringList &actions, const QVariantMap &hints, int timeout, const QString &)
{
    Notification n;
    n.appName = appName;
    n.appIcon = appIcon;
    n.summary = summary;
    // Allow the markup the spec allows (b, i, u, a, img stripped), nothing else.
    QString b = body;
    b.remove(QRegularExpression(QStringLiteral("<(?!/?(b|i|u|a)( [^>]*)?>)[^>]*>")));
    n.body = b;
    n.actions = actions;
    n.timeout = timeout;
    n.time = QDateTime::currentDateTime();
    n.desktopEntry = hints.value(QStringLiteral("desktop-entry")).toString();
    n.category = hints.value(QStringLiteral("category")).toString();
    n.urgency = hints.contains(QStringLiteral("urgency")) ? hints.value(QStringLiteral("urgency")).toInt() : 1;
    n.resident = hints.value(QStringLiteral("resident")).toBool();
    n.transient = hints.value(QStringLiteral("transient")).toBool();
    for (const char *key : {"image-data", "image_data", "icon_data"}) {
        if (hints.contains(QLatin1String(key))) {
            n.image = decodeImageData(hints.value(QLatin1String(key)).value<QDBusArgument>());
            break;
        }
    }
    for (const char *key : {"image-path", "image_path"}) {
        if (n.image.isNull() && hints.contains(QLatin1String(key))) {
            n.imagePath = hints.value(QLatin1String(key)).toString();
        }
    }
    if (n.desktopEntry.isEmpty() && !appName.isEmpty()) {
        const AppInfo a = Apps::instance()->forWindow(appName, 0);
        if (a.valid()) {
            n.desktopEntry = a.id;
        }
    }
    if (n.appIcon.isEmpty() && !n.desktopEntry.isEmpty()) {
        n.appIcon = Apps::instance()->byId(n.desktopEntry).icon;
    }

    rememberApp(groupOf(n));
    const QString rule = appRule(groupOf(n));
    if (rule == QLatin1String("off")) {
        return replacesId ? replacesId : m_nextId++; // accepted, never shown
    }
    // Do Not Disturb keeps everything in history but only critical ones pop up.
    n.popup = rule != QLatin1String("quiet") && (!dnd() || n.urgency == 2);

    const int existing = replacesId ? rowOf(replacesId) : -1;
    if (existing >= 0) {
        n.id = replacesId;
        n.popup = n.popup && (m_items[existing].popup || n.urgency == 2);
        m_items[existing] = n;
        Q_EMIT dataChanged(index(existing), index(existing));
    } else {
        n.id = replacesId ? replacesId : m_nextId++;
        beginInsertRows({}, 0, 0);
        m_items.prepend(n);
        endInsertRows();
        if (m_items.size() > kMaxHistory) {
            beginRemoveRows({}, kMaxHistory, m_items.size() - 1);
            m_items.erase(m_items.begin() + kMaxHistory, m_items.end());
            endRemoveRows();
        }
    }
    Q_EMIT unreadChanged();
    if (n.popup) {
        Q_EMIT popupRequested(n.id);
    }
    if (!n.transient) {
        m_saveTimer.start();
    }
    return n.id;
}

void Notifications::close(uint id, uint reason)
{
    const int row = rowOf(id);
    if (row >= 0) {
        beginRemoveRows({}, row, row);
        m_items.removeAt(row);
        endRemoveRows();
        Q_EMIT unreadChanged();
        m_saveTimer.start();
    }
    Q_EMIT notificationClosed(id, reason);
}

void Notifications::invokeAction(uint id, const QString &key)
{
    const int row = rowOf(id);
    if (row < 0) {
        return;
    }
    Q_EMIT actionInvoked(id, key);
    if (!m_items[row].resident) {
        close(id, Dismissed);
    }
}

void Notifications::activate(uint id)
{
    const int row = rowOf(id);
    if (row < 0) {
        return;
    }
    const Notification n = m_items[row];
    if (n.actions.contains(QStringLiteral("default"))) {
        invokeAction(id, QStringLiteral("default"));
        return;
    }
    // No default action: bring the app forward (or start it).
    if (!n.desktopEntry.isEmpty()) {
        bool raised = false;
        for (PlasmaWindow *w : WindowManagement::instance()->windows()) {
            if (Apps::instance()->forWindow(w->appId(), w->pid()).id == n.desktopEntry) {
                w->activate();
                raised = true;
                break;
            }
        }
        if (!raised) {
            Apps::instance()->launch(n.desktopEntry);
        }
    }
    expirePopup(id);
}

void Notifications::dismiss(uint id)
{
    close(id, Dismissed);
}

void Notifications::expirePopup(uint id)
{
    const int row = rowOf(id);
    if (row < 0) {
        return;
    }
    if (m_items[row].transient) {
        close(id, Expired);
        return;
    }
    m_items[row].popup = false;
    Q_EMIT dataChanged(index(row), index(row), {PopupRole});
}

void Notifications::expireAllPopups()
{
    const auto items = m_items;
    for (const Notification &n : items) {
        if (n.popup) {
            expirePopup(n.id);
        }
    }
}

void Notifications::clearAll()
{
    const auto items = m_items;
    for (const Notification &n : items) {
        if (!n.resident) {
            close(n.id, Dismissed);
        }
    }
}

void Notifications::clearApp(const QString &group)
{
    const auto items = m_items;
    for (const Notification &n : items) {
        if (groupOf(n) == group) {
            close(n.id, Dismissed);
        }
    }
}

void Notifications::markAllRead()
{
    for (Notification &n : m_items) {
        n.read = true;
    }
    if (!m_items.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(m_items.size() - 1), {ReadRole});
    }
    Q_EMIT unreadChanged();
}

int Notifications::popupCount() const
{
    return std::count_if(m_items.begin(), m_items.end(), [](const Notification &n) {
        return n.popup;
    });
}

int Notifications::unread() const
{
    return std::count_if(m_items.begin(), m_items.end(), [](const Notification &n) {
        return !n.read;
    });
}

void Notifications::setDnd(bool on)
{
    if (on == m_dnd) {
        return;
    }
    m_dnd = on;
    rulesGroup().writeEntry("DoNotDisturb", on, KConfig::Notify);
    rulesGroup().sync();
    Q_EMIT dndChanged();
    // KDE's extension: tell listeners (the NEXUS Hub Notch) that Inhibited changed.
    auto msg = QDBusMessage::createSignal(QStringLiteral("/org/freedesktop/Notifications"), QStringLiteral("org.freedesktop.DBus.Properties"),
                                          QStringLiteral("PropertiesChanged"));
    msg << QStringLiteral("org.freedesktop.Notifications") << QVariantMap{{QStringLiteral("Inhibited"), dnd()}} << QStringList{};
    QDBusConnection::sessionBus().send(msg);
}

QString Notifications::dndReason() const
{
    if (m_dnd) {
        return QStringLiteral("Do Not Disturb is on");
    }
    if (!m_inhibitors.isEmpty()) {
        return m_inhibitors.begin().value();
    }
    return {};
}

uint Notifications::inhibit(const QString &desktopEntry, const QString &reason)
{
    const uint cookie = m_nextCookie++;
    const AppInfo a = Apps::instance()->byId(desktopEntry);
    m_inhibitors.insert(cookie, (a.valid() ? a.name : desktopEntry) + QStringLiteral(": ") + reason);
    Q_EMIT dndChanged();
    return cookie;
}

void Notifications::unInhibit(uint cookie)
{
    if (m_inhibitors.remove(cookie)) {
        Q_EMIT dndChanged();
    }
}

QString Notifications::appRule(const QString &group) const
{
    return rulesGroup().readEntry(QStringLiteral("App-") + group, QStringLiteral("show"));
}

void Notifications::rememberApp(const QString &group)
{
    if (group.isEmpty() || m_known.contains(group)) {
        return;
    }
    KConfigGroup g = rulesGroup();
    QStringList known = g.readEntry("KnownApps", QStringList());
    m_known = QSet<QString>(known.begin(), known.end());
    if (!m_known.contains(group)) {
        known << group;
        m_known.insert(group);
        g.writeEntry("KnownApps", known);
        g.sync();
    }
}

void Notifications::setAppRule(const QString &group, const QString &rule)
{
    KConfigGroup g = rulesGroup();
    if (rule == QLatin1String("show")) {
        g.deleteEntry(QStringLiteral("App-") + group);
    } else {
        g.writeEntry(QStringLiteral("App-") + group, rule);
    }
    QStringList known = g.readEntry("KnownApps", QStringList());
    if (!known.contains(group)) {
        known << group;
        g.writeEntry("KnownApps", known);
    }
    g.sync();
}

QVariantList Notifications::knownApps() const
{
    QStringList groups = rulesGroup().readEntry("KnownApps", QStringList());
    for (const Notification &n : m_items) {
        if (!groups.contains(groupOf(n))) {
            groups << groupOf(n);
        }
    }
    QVariantList out;
    for (const QString &g : groups) {
        const AppInfo a = Apps::instance()->byId(g);
        out << QVariantMap{{QStringLiteral("group"), g},
                           {QStringLiteral("name"), a.valid() ? a.name : g},
                           {QStringLiteral("icon"), a.valid() ? a.icon : QStringLiteral("preferences-desktop-notification")},
                           {QStringLiteral("rule"), appRule(g)}};
    }
    return out;
}

QString Notifications::groupName(const QString &group) const
{
    const AppInfo a = Apps::instance()->byId(group);
    if (a.valid()) {
        return a.name;
    }
    for (const Notification &n : m_items) {
        if (groupOf(n) == group && !n.appName.isEmpty()) {
            return n.appName;
        }
    }
    return group.isEmpty() ? QStringLiteral("Other") : group;
}

QImage Notifications::image(uint id) const
{
    const int row = rowOf(id);
    return row >= 0 ? m_items[row].image : QImage();
}

int Notifications::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant Notifications::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) {
        return {};
    }
    const Notification &n = m_items[index.row()];
    switch (role) {
    case IdRole:
        return n.id;
    case AppNameRole: {
        const AppInfo a = Apps::instance()->byId(n.desktopEntry);
        return a.valid() ? a.name : (n.appName.isEmpty() ? QStringLiteral("Notification") : n.appName);
    }
    case AppIconRole:
        if (n.appIcon.startsWith(QLatin1String("file://")) || n.appIcon.startsWith(QLatin1Char('/'))) {
            return n.appIcon.startsWith(QLatin1Char('/')) ? QUrl::fromLocalFile(n.appIcon).toString() : n.appIcon;
        }
        return n.appIcon.isEmpty() ? QStringLiteral("preferences-desktop-notification") : n.appIcon;
    case DesktopEntryRole:
        return n.desktopEntry;
    case SummaryRole:
        return n.summary;
    case BodyRole:
        return n.body;
    case ImageRole:
        if (!n.image.isNull()) {
            return QStringLiteral("image://notification/%1").arg(n.id);
        }
        if (!n.imagePath.isEmpty()) {
            return n.imagePath.startsWith(QLatin1Char('/')) ? QUrl::fromLocalFile(n.imagePath).toString() : n.imagePath;
        }
        return QString();
    case ActionsRole: {
        QVariantList list;
        for (int i = 0; i + 1 < n.actions.size(); i += 2) {
            if (n.actions[i] != QLatin1String("default")) {
                list << QVariantMap{{QStringLiteral("key"), n.actions[i]}, {QStringLiteral("label"), n.actions[i + 1]}};
            }
        }
        return list;
    }
    case UrgencyRole:
        return n.urgency;
    case TimeRole:
        return n.time;
    case PopupRole:
        return n.popup;
    case ReadRole:
        return n.read;
    case TimeoutRole:
        return n.timeout;
    case GroupRole:
        return groupOf(n);
    }
    return {};
}

QHash<int, QByteArray> Notifications::roleNames() const
{
    return {{IdRole, "notificationId"}, {AppNameRole, "appName"}, {AppIconRole, "appIcon"}, {DesktopEntryRole, "desktopEntry"},
            {SummaryRole, "summary"},   {BodyRole, "body"},       {ImageRole, "image"},     {ActionsRole, "actions"},
            {UrgencyRole, "urgency"},   {TimeRole, "time"},       {PopupRole, "popup"},     {ReadRole, "read"},
            {TimeoutRole, "timeout"},   {GroupRole, "group"}};
}

void Notifications::save()
{
    QJsonArray arr;
    for (const Notification &n : std::as_const(m_items)) {
        if (n.transient) {
            continue;
        }
        arr << QJsonObject{{QStringLiteral("app"), n.appName},         {QStringLiteral("icon"), n.appIcon},
                           {QStringLiteral("entry"), n.desktopEntry}, {QStringLiteral("summary"), n.summary},
                           {QStringLiteral("body"), n.body},          {QStringLiteral("urgency"), n.urgency},
                           {QStringLiteral("time"), n.time.toString(Qt::ISODate)}, {QStringLiteral("read"), n.read}};
    }
    QDir().mkpath(QFileInfo(historyPath()).absolutePath());
    QFile f(historyPath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Compact));
    }
}

void Notifications::load()
{
    QFile f(historyPath());
    if (!f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        Notification n;
        n.id = m_nextId++;
        n.appName = o.value(QStringLiteral("app")).toString();
        n.appIcon = o.value(QStringLiteral("icon")).toString();
        n.desktopEntry = o.value(QStringLiteral("entry")).toString();
        n.summary = o.value(QStringLiteral("summary")).toString();
        n.body = o.value(QStringLiteral("body")).toString();
        n.urgency = o.value(QStringLiteral("urgency")).toInt(1);
        n.time = QDateTime::fromString(o.value(QStringLiteral("time")).toString(), Qt::ISODate);
        n.read = o.value(QStringLiteral("read")).toBool();
        n.popup = false;
        m_items << n;
    }
}

// ---------------------------------------------------------------------------

NotificationServer::NotificationServer(Notifications *model)
    : QObject(model)
    , m_model(model)
{
    connect(model, &Notifications::notificationClosed, this, &NotificationServer::NotificationClosed);
    connect(model, &Notifications::actionInvoked, this, &NotificationServer::ActionInvoked);
}

uint NotificationServer::Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary, const QString &body,
                                const QStringList &actions, const QVariantMap &hints, int expire_timeout)
{
    return m_model->notify(app_name, replaces_id, app_icon, summary, body, actions, hints, expire_timeout,
                           calledFromDBus() ? message().service() : QString());
}

void NotificationServer::CloseNotification(uint id)
{
    m_model->close(id, ClosedByCall);
}

QStringList NotificationServer::GetCapabilities()
{
    return {QStringLiteral("body"), QStringLiteral("body-markup"), QStringLiteral("body-hyperlinks"), QStringLiteral("actions"),
            QStringLiteral("icon-static"), QStringLiteral("persistence"), QStringLiteral("inhibitions")};
}

QString NotificationServer::GetServerInformation(QString &vendor, QString &version, QString &spec_version)
{
    vendor = QStringLiteral("NEXUS");
    version = QStringLiteral(NEXUS_VERSION);
    spec_version = QStringLiteral("1.2");
    return QStringLiteral("NEXUS Notifications");
}

uint NotificationServer::Inhibit(const QString &desktop_entry, const QString &reason, const QVariantMap &)
{
    return m_model->inhibit(desktop_entry, reason);
}

void NotificationServer::UnInhibit(uint cookie)
{
    m_model->unInhibit(cookie);
}

QImage NotificationImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QImage img = Notifications::instance()->image(id.toUInt());
    if (img.isNull()) {
        img = QImage(QSize(1, 1), QImage::Format_ARGB32);
        img.fill(Qt::transparent);
    } else if (requestedSize.isValid()) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (size) {
        *size = img.size();
    }
    return img;
}
