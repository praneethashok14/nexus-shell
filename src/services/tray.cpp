#include "tray.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDateTime>
#include <QFile>
#include <QIcon>
#include <QRegularExpression>
#include <QtEndian>
#include <unistd.h>

static const QString kWatcher = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString kWatcherPath = QStringLiteral("/StatusNotifierWatcher");
static const QString kItemIface = QStringLiteral("org.kde.StatusNotifierItem");
static const QString kMenuIface = QStringLiteral("com.canonical.dbusmenu");

static TrayModel *s_self = nullptr;

TrayModel *TrayModel::self()
{
    return s_self;
}

TrayModel *TrayModel::create(QQmlEngine *, QJSEngine *)
{
    // One StatusNotifierHost per shell, shared by the panels of every screen.
    auto *m = s_self ? s_self : new TrayModel;
    QJSEngine::setObjectOwnership(m, QJSEngine::CppOwnership);
    return m;
}

TrayModel::TrayModel(QObject *parent)
    : QAbstractListModel(parent)
{
    s_self = this;
    auto bus = QDBusConnection::sessionBus();
    m_hostName = QStringLiteral("org.kde.StatusNotifierHost-%1").arg(getpid());
    bus.registerService(m_hostName);
    m_watcher = new QDBusServiceWatcher(kWatcher, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &newOwner) {
        beginResetModel();
        m_items.clear();
        endResetModel();
        if (!newOwner.isEmpty()) {
            connectWatcher();
        } else {
            m_watcherAvailable = false;
            Q_EMIT watcherAvailableChanged();
        }
    });
    bus.connect(kWatcher, kWatcherPath, kWatcher, QStringLiteral("StatusNotifierItemRegistered"), this, SLOT(addItem(QString)));
    bus.connect(kWatcher, kWatcherPath, kWatcher, QStringLiteral("StatusNotifierItemUnregistered"), this, SLOT(removeItem(QString)));
    if (bus.interface()->isServiceRegistered(kWatcher)) {
        connectWatcher();
    } else {
        // kded6 provides the watcher and is D-Bus activatable through its module.
        bus.interface()->startService(QStringLiteral("org.kde.kded6"));
    }
}

void TrayModel::connectWatcher()
{
    auto bus = QDBusConnection::sessionBus();
    auto reg = QDBusMessage::createMethodCall(kWatcher, kWatcherPath, kWatcher, QStringLiteral("RegisterStatusNotifierHost"));
    reg << m_hostName;
    bus.asyncCall(reg);
    auto get = QDBusMessage::createMethodCall(kWatcher, kWatcherPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    get << kWatcher << QStringLiteral("RegisteredStatusNotifierItems");
    auto *w = new QDBusPendingCallWatcher(bus.asyncCall(get), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QDBusVariant> r = *w;
        if (r.isError()) {
            return;
        }
        m_watcherAvailable = true;
        Q_EMIT watcherAvailableChanged();
        const QStringList items = r.value().variant().toStringList();
        for (const QString &i : items) {
            addItem(i);
        }
    });
}

static void splitServicePath(const QString &s, QString *service, QString *path)
{
    const int slash = s.indexOf(QLatin1Char('/'));
    if (slash < 0) {
        *service = s;
        *path = QStringLiteral("/StatusNotifierItem");
    } else {
        *service = s.left(slash);
        *path = s.mid(slash);
    }
}

void TrayModel::addItem(const QString &serviceAndPath)
{
    if (rowOf(serviceAndPath) >= 0) {
        return;
    }
    TrayItem item;
    item.key = serviceAndPath;
    splitServicePath(serviceAndPath, &item.service, &item.path);
    beginInsertRows({}, m_items.size(), m_items.size());
    m_items << item;
    endInsertRows();
    auto bus = QDBusConnection::sessionBus();
    for (const char *sig : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewToolTip", "NewStatus", "NewMenu"}) {
        bus.connect(item.service, item.path, kItemIface, QLatin1String(sig), this, SLOT(refreshSender()));
    }
    refresh(serviceAndPath);
}

void TrayModel::removeItem(const QString &serviceAndPath)
{
    const int row = rowOf(serviceAndPath);
    if (row < 0) {
        return;
    }
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
}

int TrayModel::rowOf(const QString &key) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].key == key) {
            return i;
        }
    }
    return -1;
}

// SNI pixmaps: a(iiay), ARGB32 in network byte order. Pick the largest.
static QImage bestPixmap(const QDBusArgument &arg)
{
    QImage best;
    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0;
        QByteArray data;
        arg.beginStructure();
        arg >> w >> h >> data;
        arg.endStructure();
        if (w <= 0 || h <= 0 || data.size() < w * h * 4 || (w * h) <= best.width() * best.height()) {
            continue;
        }
        QImage img(w, h, QImage::Format_ARGB32);
        const quint32 *src = reinterpret_cast<const quint32 *>(data.constData());
        for (int y = 0; y < h; ++y) {
            quint32 *dst = reinterpret_cast<quint32 *>(img.scanLine(y));
            for (int x = 0; x < w; ++x) {
                dst[x] = qFromBigEndian(src[y * w + x]);
            }
        }
        best = img;
    }
    arg.endArray();
    return best;
}

void TrayModel::refresh(const QString &key)
{
    const int row = rowOf(key);
    if (row < 0) {
        return;
    }
    const TrayItem &it = m_items[row];
    auto msg = QDBusMessage::createMethodCall(it.service, it.path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
    msg << kItemIface;
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, key](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QVariantMap> r = *w;
        const int row = rowOf(key);
        if (r.isError() || row < 0) {
            return;
        }
        const QVariantMap p = r.value();
        TrayItem &it = m_items[row];
        it.id = p.value(QStringLiteral("Id")).toString();
        it.title = p.value(QStringLiteral("Title")).toString();
        it.status = p.value(QStringLiteral("Status")).toString();
        it.category = p.value(QStringLiteral("Category")).toString();
        it.iconName = p.value(QStringLiteral("IconName")).toString();
        it.attentionIconName = p.value(QStringLiteral("AttentionIconName")).toString();
        it.iconThemePath = p.value(QStringLiteral("IconThemePath")).toString();
        it.itemIsMenu = p.value(QStringLiteral("ItemIsMenu")).toBool();
        it.menuPath = p.value(QStringLiteral("Menu")).value<QDBusObjectPath>().path();
        if (p.contains(QStringLiteral("IconPixmap"))) {
            it.icon = bestPixmap(p.value(QStringLiteral("IconPixmap")).value<QDBusArgument>());
        }
        if (p.contains(QStringLiteral("AttentionIconPixmap"))) {
            it.attentionIcon = bestPixmap(p.value(QStringLiteral("AttentionIconPixmap")).value<QDBusArgument>());
        }
        if (p.contains(QStringLiteral("ToolTip"))) {
            // (sa(iiay)ss): icon name, icon pixmaps, title, text
            const QDBusArgument tt = p.value(QStringLiteral("ToolTip")).value<QDBusArgument>();
            QString iconName, title, text;
            tt.beginStructure();
            tt >> iconName;
            bestPixmap(tt);
            tt >> title >> text;
            tt.endStructure();
            it.tooltipTitle = title;
            it.tooltipText = text;
        }
        it.iconSerial++;
        Q_EMIT dataChanged(index(row), index(row));
    });
}

void TrayModel::refreshSender()
{
    // Items are keyed by service+path; a signal tells us only the sender's unique
    // name, so refresh every item from that connection.
    const QString sender = message().service();
    auto *iface = QDBusConnection::sessionBus().interface();
    for (const TrayItem &it : std::as_const(m_items)) {
        if (it.service == sender || iface->serviceOwner(it.service).value() == sender) {
            refresh(it.key);
        }
    }
}

int TrayModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant TrayModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) {
        return {};
    }
    const TrayItem &it = m_items[index.row()];
    switch (role) {
    case KeyRole:
        return it.key;
    case IdRole:
        return it.id;
    case TitleRole:
        return it.title.isEmpty() ? it.id : it.title;
    case StatusRole:
        return it.status;
    case CategoryRole:
        return it.category;
    case IconRole: {
        const bool attention = it.status == QLatin1String("NeedsAttention");
        const QString name = attention && !it.attentionIconName.isEmpty() ? it.attentionIconName : it.iconName;
        if (!name.isEmpty() && (name.startsWith(QLatin1Char('/')) || QIcon::hasThemeIcon(name) || it.iconThemePath.isEmpty())) {
            if (name.startsWith(QLatin1Char('/'))) {
                return QStringLiteral("file://") + name;
            }
            if (QIcon::hasThemeIcon(name) || (it.icon.isNull() && it.attentionIcon.isNull())) {
                return name;
            }
        }
        if (!name.isEmpty() && !it.iconThemePath.isEmpty()) {
            // Item ships its own icon folder.
            for (const char *ext : {".png", ".svg"}) {
                const QString f = it.iconThemePath + QLatin1Char('/') + name + QLatin1String(ext);
                if (QFile::exists(f)) {
                    return QStringLiteral("file://") + f;
                }
            }
        }
        return QStringLiteral("image://tray/%1@%2").arg(QString::fromLatin1(it.key.toUtf8().toBase64(QByteArray::Base64UrlEncoding))).arg(it.iconSerial);
    }
    case TooltipRole: {
        QString t = it.tooltipTitle.isEmpty() ? (it.title.isEmpty() ? it.id : it.title) : it.tooltipTitle;
        if (!it.tooltipText.isEmpty()) {
            QString body = it.tooltipText;
            body.remove(QRegularExpression(QStringLiteral("<[^>]*>")));
            t += QLatin1Char('\n') + body;
        }
        return t;
    }
    case HasMenuRole:
        return !it.menuPath.isEmpty();
    }
    return {};
}

QHash<int, QByteArray> TrayModel::roleNames() const
{
    return {{KeyRole, "key"}, {IdRole, "itemId"}, {TitleRole, "title"}, {StatusRole, "status"}, {IconRole, "iconSource"},
            {TooltipRole, "tooltip"}, {HasMenuRole, "hasMenu"}, {CategoryRole, "category"}};
}

QImage TrayModel::iconImage(const QString &key) const
{
    const int row = rowOf(key);
    if (row < 0) {
        return {};
    }
    const TrayItem &it = m_items[row];
    if (it.status == QLatin1String("NeedsAttention") && !it.attentionIcon.isNull()) {
        return it.attentionIcon;
    }
    if (!it.icon.isNull()) {
        return it.icon;
    }
    return QIcon::fromTheme(it.iconName, QIcon::fromTheme(QStringLiteral("application-x-executable"))).pixmap(64).toImage();
}

static void callItem(const TrayItem &it, const QString &method, const QVariantList &args)
{
    auto msg = QDBusMessage::createMethodCall(it.service, it.path, kItemIface, method);
    msg.setArguments(args);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void TrayModel::activate(const QString &key, int x, int y)
{
    const int row = rowOf(key);
    if (row < 0) {
        return;
    }
    const TrayItem &it = m_items[row];
    if (it.itemIsMenu && !it.menuPath.isEmpty()) {
        return; // QML shows the menu instead
    }
    callItem(it, QStringLiteral("Activate"), {x, y});
}

void TrayModel::secondaryActivate(const QString &key, int x, int y)
{
    if (const int row = rowOf(key); row >= 0) {
        callItem(m_items[row], QStringLiteral("SecondaryActivate"), {x, y});
    }
}

void TrayModel::scroll(const QString &key, int delta, bool horizontal)
{
    if (const int row = rowOf(key); row >= 0) {
        callItem(m_items[row], QStringLiteral("Scroll"), {delta, horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical")});
    }
}

bool TrayModel::hasMenu(const QString &key) const
{
    const int row = rowOf(key);
    return row >= 0 && !m_items[row].menuPath.isEmpty();
}

void TrayModel::contextMenu(const QString &key, int x, int y)
{
    if (const int row = rowOf(key); row >= 0) {
        callItem(m_items[row], QStringLiteral("ContextMenu"), {x, y});
    }
}

// DBusMenu layout: (ia{sv}av)
static QVariantMap parseLayout(const QDBusArgument &arg)
{
    int id = 0;
    QVariantMap props;
    QVariantList children;
    arg.beginStructure();
    arg >> id >> props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant v;
        arg >> v;
        children << parseLayout(v.variant().value<QDBusArgument>());
    }
    arg.endArray();
    arg.endStructure();

    QVariantMap out;
    out[QStringLiteral("id")] = id;
    QString label = props.value(QStringLiteral("label")).toString();
    // "_File" mnemonics -> "File", "__" -> "_"
    label.replace(QStringLiteral("__"), QStringLiteral("\x01")).remove(QLatin1Char('_')).replace(QLatin1Char('\x01'), QLatin1Char('_'));
    out[QStringLiteral("label")] = label;
    out[QStringLiteral("icon")] = props.value(QStringLiteral("icon-name")).toString();
    out[QStringLiteral("enabled")] = props.value(QStringLiteral("enabled"), true).toBool();
    out[QStringLiteral("visible")] = props.value(QStringLiteral("visible"), true).toBool();
    out[QStringLiteral("separator")] = props.value(QStringLiteral("type")).toString() == QLatin1String("separator");
    const QString toggle = props.value(QStringLiteral("toggle-type")).toString();
    out[QStringLiteral("checkable")] = !toggle.isEmpty();
    out[QStringLiteral("checked")] = props.value(QStringLiteral("toggle-state")).toInt() == 1;
    out[QStringLiteral("children")] = children;
    return out;
}

QVariantList TrayModel::menu(const QString &key, int parentId)
{
    const int row = rowOf(key);
    if (row < 0 || m_items[row].menuPath.isEmpty()) {
        return {};
    }
    const TrayItem &it = m_items[row];
    auto bus = QDBusConnection::sessionBus();
    auto about = QDBusMessage::createMethodCall(it.service, it.menuPath, kMenuIface, QStringLiteral("AboutToShow"));
    about << parentId;
    bus.call(about, QDBus::Block, 300);
    auto msg = QDBusMessage::createMethodCall(it.service, it.menuPath, kMenuIface, QStringLiteral("GetLayout"));
    msg << parentId << -1 << QStringList{};
    const QDBusMessage reply = bus.call(msg, QDBus::Block, 1000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        return {};
    }
    return parseLayout(reply.arguments().at(1).value<QDBusArgument>()).value(QStringLiteral("children")).toList();
}

void TrayModel::menuEvent(const QString &key, int id)
{
    const int row = rowOf(key);
    if (row < 0 || m_items[row].menuPath.isEmpty()) {
        return;
    }
    const TrayItem &it = m_items[row];
    auto msg = QDBusMessage::createMethodCall(it.service, it.menuPath, kMenuIface, QStringLiteral("Event"));
    msg << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0)) << uint(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().asyncCall(msg);
}

QImage TrayIconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QString encoded = id.section(QLatin1Char('@'), 0, 0);
    const QString key = QString::fromUtf8(QByteArray::fromBase64(encoded.toLatin1(), QByteArray::Base64UrlEncoding));
    QImage img = TrayModel::self() ? TrayModel::self()->iconImage(key) : QImage();
    if (img.isNull()) {
        img = QImage(requestedSize.isValid() ? requestedSize : QSize(22, 22), QImage::Format_ARGB32);
        img.fill(Qt::transparent);
    } else if (requestedSize.isValid()) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (size) {
        *size = img.size();
    }
    return img;
}
