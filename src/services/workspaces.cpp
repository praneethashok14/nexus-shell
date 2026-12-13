#include "workspaces.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

static const QString kService = QStringLiteral("org.kde.KWin");
static const QString kPath = QStringLiteral("/VirtualDesktopManager");
static const QString kIface = QStringLiteral("org.kde.KWin.VirtualDesktopManager");

Workspaces::Workspaces(QObject *parent)
    : QAbstractListModel(parent)
{
    auto bus = QDBusConnection::sessionBus();
    for (const char *sig : {"countChanged", "desktopCreated", "desktopRemoved", "desktopDataChanged"}) {
        bus.connect(kService, kPath, kIface, QLatin1String(sig), this, SLOT(reload()));
    }
    bus.connect(kService, kPath, kIface, QStringLiteral("currentChanged"), this, SLOT(onCurrentChanged(QString)));
    auto *w = new QDBusServiceWatcher(kService, bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(w, &QDBusServiceWatcher::serviceRegistered, this, &Workspaces::reload);
    reload();
}

void Workspaces::reload()
{
    auto bus = QDBusConnection::sessionBus();
    auto msg = QDBusMessage::createMethodCall(kService, kPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
    msg << kIface;
    QDBusReply<QVariantMap> r = bus.call(msg, QDBus::Block, 1000);
    if (!r.isValid()) {
        return;
    }
    QList<Desktop> list;
    const QDBusArgument arg = r.value().value(QStringLiteral("desktops")).value<QDBusArgument>();
    arg.beginArray();
    while (!arg.atEnd()) {
        Desktop d;
        arg.beginStructure();
        arg >> d.number >> d.id >> d.name;
        arg.endStructure();
        list << d;
    }
    arg.endArray();
    const int oldCount = m_desktops.size();
    beginResetModel();
    m_desktops = list;
    m_current = r.value().value(QStringLiteral("current")).toString();
    endResetModel();
    if (oldCount != m_desktops.size()) {
        Q_EMIT countChanged();
    }
    Q_EMIT currentChanged();
}

void Workspaces::onCurrentChanged(const QString &id)
{
    m_current = id;
    if (!m_desktops.isEmpty()) {
        Q_EMIT dataChanged(index(0), index(m_desktops.size() - 1), {CurrentRole});
    }
    Q_EMIT currentChanged();
}

int Workspaces::currentIndex() const
{
    for (int i = 0; i < m_desktops.size(); ++i) {
        if (m_desktops[i].id == m_current) {
            return i;
        }
    }
    return -1;
}

int Workspaces::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_desktops.size();
}

QVariant Workspaces::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_desktops.size()) {
        return {};
    }
    const Desktop &d = m_desktops[index.row()];
    switch (role) {
    case IdRole:
        return d.id;
    case NameRole:
        return d.name;
    case NumberRole:
        return index.row() + 1;
    case CurrentRole:
        return d.id == m_current;
    }
    return {};
}

QHash<int, QByteArray> Workspaces::roleNames() const
{
    return {{IdRole, "workspaceId"}, {NameRole, "name"}, {NumberRole, "number"}, {CurrentRole, "current"}};
}

void Workspaces::activate(const QString &id)
{
    auto msg = QDBusMessage::createMethodCall(kService, kPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"));
    msg << kIface << QStringLiteral("current") << QVariant::fromValue(QDBusVariant(id));
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Workspaces::next()
{
    if (!m_desktops.isEmpty()) {
        activate(m_desktops[(currentIndex() + 1) % m_desktops.size()].id);
    }
}

void Workspaces::previous()
{
    if (!m_desktops.isEmpty()) {
        activate(m_desktops[(currentIndex() - 1 + m_desktops.size()) % m_desktops.size()].id);
    }
}

void Workspaces::add()
{
    auto msg = QDBusMessage::createMethodCall(kService, kPath, kIface, QStringLiteral("createDesktop"));
    msg << uint(m_desktops.size()) << QStringLiteral("Workspace %1").arg(m_desktops.size() + 1);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Workspaces::remove(const QString &id)
{
    if (m_desktops.size() <= 1) {
        return;
    }
    auto msg = QDBusMessage::createMethodCall(kService, kPath, kIface, QStringLiteral("removeDesktop"));
    msg << id;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Workspaces::rename(const QString &id, const QString &name)
{
    auto msg = QDBusMessage::createMethodCall(kService, kPath, kIface, QStringLiteral("setDesktopName"));
    msg << id << name;
    QDBusConnection::sessionBus().asyncCall(msg);
}

static void invokeKWinShortcut(const QString &name)
{
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                                              QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("invokeShortcut"));
    msg << name;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Workspaces::overview()
{
    invokeKWinShortcut(QStringLiteral("Overview"));
}

void Workspaces::gridView()
{
    invokeKWinShortcut(QStringLiteral("Grid View"));
}
