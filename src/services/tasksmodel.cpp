#include "tasksmodel.h"
#include "windows.h"

#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>
#include <QUrl>

static const QString kHubId = QStringLiteral("io.github.praneethashok14.nexus");

TasksModel::TasksModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_pinned = loadPinned();
    auto *wm = WindowManagement::instance();
    connect(wm, &WindowManagement::activeChanged, this, [this] {
        Q_EMIT availableChanged();
        rebuild();
    });
    connect(wm, &WindowManagement::windowAdded, this, &TasksModel::rebuild);
    connect(wm, &WindowManagement::windowRemoved, this, &TasksModel::rebuild);
    connect(wm, &WindowManagement::windowChanged, this, [this](PlasmaWindow *w) {
        if (w->isActive() && m_activeUuid != w->uuid()) {
            m_activeUuid = w->uuid();
            m_lastActivePerKey.insert(keyFor(w), w->uuid());
            Q_EMIT activeChanged();
        } else if (!w->isActive() && m_activeUuid == w->uuid()) {
            m_activeUuid.clear();
            Q_EMIT activeChanged();
        } else if (w->isActive()) {
            Q_EMIT activeChanged(); // title change
        }
        rebuild();
    });
    connect(wm, &WindowManagement::showingDesktopChanged, this, &TasksModel::showingDesktopChanged);
    connect(Apps::instance(), &Apps::databaseChanged, this, [this] {
        beginResetModel();
        m_entries.clear();
        endResetModel();
        rebuild();
    });
    // Pinned apps edited elsewhere (NEXUS Settings, another panel).
    auto cfg = KSharedConfig::openConfig(QStringLiteral("nexus/shellrc"), KConfig::NoGlobals);
    static KConfigWatcher::Ptr watcher = KConfigWatcher::create(cfg);
    connect(watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == QLatin1String("Panel")) {
            const QStringList p = loadPinned();
            if (p != m_pinned) {
                m_pinned = p;
                rebuild();
            }
        }
    });
    rebuild();
}

QStringList TasksModel::loadPinned() const
{
    auto cfg = KSharedConfig::openConfig(QStringLiteral("nexus/shellrc"), KConfig::NoGlobals);
    cfg->reparseConfiguration();
    const KConfigGroup g = cfg->group(QStringLiteral("Panel"));
    if (g.hasKey("Pinned")) {
        return g.readEntry("Pinned", QStringList());
    }
    // First start: NEXUS itself, then the usual everyday apps that are installed.
    QStringList defaults;
    for (const QString &id : {kHubId, QStringLiteral("org.kde.dolphin"), QStringLiteral("firefox"), QStringLiteral("chromium"),
                              QStringLiteral("org.kde.konsole"), QStringLiteral("org.kde.kate")}) {
        if (Apps::instance()->byId(id).valid()) {
            defaults << id;
        }
    }
    return defaults;
}

void TasksModel::savePinned()
{
    auto cfg = KSharedConfig::openConfig(QStringLiteral("nexus/shellrc"), KConfig::NoGlobals);
    cfg->group(QStringLiteral("Panel")).writeEntry("Pinned", m_pinned, KConfig::Notify);
    cfg->sync();
}

bool TasksModel::visibleWindow(PlasmaWindow *w) const
{
    if (w->skipTaskbar()) {
        return false;
    }
    // NEXUS Hub's floating surfaces aren't tasks (Tauri can't mark them skip-taskbar on Wayland).
    const QString t = w->title();
    if ((w->appId() == QLatin1String("nexus") || w->appId() == kHubId)
        && (t == QLatin1String("Nexus Search") || t == QLatin1String("NEXUS Notch"))) {
        return false;
    }
    return true;
}

QString TasksModel::keyFor(PlasmaWindow *w) const
{
    const AppInfo a = Apps::instance()->forWindow(w->appId(), w->pid());
    if (a.valid()) {
        return a.id;
    }
    return QStringLiteral("window:") + (w->appId().isEmpty() ? w->uuid() : w->appId());
}

void TasksModel::rebuild()
{
    QList<Entry> next;
    QHash<QString, int> pos;
    for (const QString &id : std::as_const(m_pinned)) {
        const AppInfo a = Apps::instance()->byId(id);
        if (!a.valid()) {
            continue; // uninstalled: keep it in the list (it may come back) but don't show it
        }
        Entry e;
        e.key = a.id;
        e.app = a;
        e.pinned = true;
        pos.insert(e.key, next.size());
        next << e;
    }
    const auto windows = WindowManagement::instance()->windows();
    for (PlasmaWindow *w : windows) {
        if (!visibleWindow(w)) {
            continue;
        }
        const QString key = keyFor(w);
        int i = pos.value(key, -1);
        if (i < 0) {
            Entry e;
            e.key = key;
            e.app = Apps::instance()->forWindow(w->appId(), w->pid());
            if (!e.app.valid()) {
                e.app.name = w->appId().isEmpty() ? w->title() : w->appId();
                e.app.icon = w->themedIcon().isEmpty() ? QStringLiteral("image://window/") + w->uuid() : w->themedIcon();
            }
            i = next.size();
            pos.insert(key, i);
            next << e;
        }
        next[i].windows << w->uuid();
    }
    for (Entry &e : next) {
        e.lastActive = m_lastActivePerKey.value(e.key);
        if (!e.windows.contains(e.lastActive)) {
            e.lastActive = e.windows.isEmpty() ? QString() : e.windows.last();
        }
    }

    bool sameKeys = next.size() == m_entries.size();
    for (int i = 0; sameKeys && i < next.size(); ++i) {
        sameKeys = next[i].key == m_entries[i].key;
    }
    if (sameKeys) {
        m_entries = next;
        if (!m_entries.isEmpty()) {
            Q_EMIT dataChanged(this->index(0), this->index(m_entries.size() - 1));
        }
    } else {
        beginResetModel();
        m_entries = next;
        endResetModel();
    }
}

int TasksModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

PlasmaWindow *TasksModel::bestWindow(const Entry &e) const
{
    return WindowManagement::instance()->window(e.lastActive);
}

QVariant TasksModel::data(const QModelIndex &idx, int role) const
{
    if (!idx.isValid() || idx.row() >= m_entries.size()) {
        return {};
    }
    const Entry &e = m_entries.at(idx.row());
    auto *wm = WindowManagement::instance();
    switch (role) {
    case AppIdRole:
        return e.key;
    case NameRole:
    case Qt::DisplayRole:
        return e.app.name;
    case IconRole:
        return e.app.icon.isEmpty() ? QStringLiteral("application-x-executable") : e.app.icon;
    case PinnedRole:
        return e.pinned;
    case RunningRole:
        return !e.windows.isEmpty();
    case WindowCountRole:
        return e.windows.size();
    case ActiveRole:
        return e.windows.contains(m_activeUuid);
    case MinimizedRole: {
        for (const QString &u : e.windows) {
            if (auto *w = wm->window(u); w && !w->isMinimized()) {
                return false;
            }
        }
        return !e.windows.isEmpty();
    }
    case AttentionRole:
        for (const QString &u : e.windows) {
            if (auto *w = wm->window(u); w && w->demandsAttention()) {
                return true;
            }
        }
        return false;
    case TitleRole:
        if (auto *w = bestWindow(e)) {
            return w->title();
        }
        return e.app.genericName.isEmpty() ? e.app.name : e.app.genericName;
    case ActionsRole: {
        QVariantList list;
        for (const QString &a : e.app.actions) {
            const QStringList p = a.split(QLatin1Char('|'));
            list << QVariantMap{{QStringLiteral("name"), p.value(0)}, {QStringLiteral("text"), p.value(1)}, {QStringLiteral("icon"), p.value(2)}};
        }
        return list;
    }
    }
    return {};
}

QHash<int, QByteArray> TasksModel::roleNames() const
{
    return {{AppIdRole, "appId"},     {NameRole, "name"},         {IconRole, "iconName"},   {PinnedRole, "pinned"},
            {RunningRole, "running"}, {WindowCountRole, "windowCount"}, {ActiveRole, "active"}, {MinimizedRole, "minimized"},
            {AttentionRole, "attention"}, {TitleRole, "title"},   {ActionsRole, "actions"}};
}

bool TasksModel::available() const
{
    return WindowManagement::instance()->isActive();
}

bool TasksModel::showingDesktop() const
{
    return WindowManagement::instance()->showingDesktop();
}

void TasksModel::setShowingDesktop(bool show)
{
    WindowManagement::instance()->setShowingDesktop(show);
}

QString TasksModel::activeTitle() const
{
    auto *w = WindowManagement::instance()->window(m_activeUuid);
    return w ? w->title() : QString();
}

void TasksModel::activate(int row)
{
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    const Entry &e = m_entries.at(row);
    auto *wm = WindowManagement::instance();
    if (e.windows.isEmpty()) {
        Apps::instance()->launch(e.key);
        return;
    }
    if (e.windows.size() == 1) {
        auto *w = wm->window(e.windows.first());
        if (!w) {
            return;
        }
        if (w->isActive()) {
            w->setMinimized(true);
        } else {
            w->activate();
        }
        return;
    }
    // Several windows: cycle through them, starting after the active one.
    int cur = e.windows.indexOf(m_activeUuid);
    if (cur < 0) {
        if (auto *w = bestWindow(e)) {
            w->activate();
        }
        return;
    }
    if (auto *w = wm->window(e.windows.at((cur + 1) % e.windows.size()))) {
        w->activate();
    }
}

void TasksModel::newInstance(int row)
{
    if (row >= 0 && row < m_entries.size() && m_entries.at(row).app.valid()) {
        Apps::instance()->launch(m_entries.at(row).key);
    }
}

void TasksModel::launchWithUrls(int row, const QList<QUrl> &urls)
{
    if (row >= 0 && row < m_entries.size() && m_entries.at(row).app.valid()) {
        Apps::instance()->launch(m_entries.at(row).key, urls);
    }
}

void TasksModel::runAction(int row, const QString &action)
{
    if (row >= 0 && row < m_entries.size()) {
        Apps::instance()->runAction(m_entries.at(row).key, action);
    }
}

void TasksModel::pin(const QString &desktopId)
{
    const AppInfo a = Apps::instance()->byId(desktopId);
    if (a.valid() && !m_pinned.contains(a.id)) {
        m_pinned << a.id;
        savePinned();
        rebuild();
    }
}

void TasksModel::togglePinned(int row)
{
    if (row < 0 || row >= m_entries.size() || !m_entries.at(row).app.valid()) {
        return;
    }
    const QString id = m_entries.at(row).key;
    if (m_pinned.contains(id)) {
        m_pinned.removeAll(id);
    } else {
        // Pinning a running app puts it right after the last pinned one.
        m_pinned << id;
    }
    savePinned();
    rebuild();
}

void TasksModel::movePinned(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_entries.size() || to >= m_entries.size() || from == to) {
        return;
    }
    if (!m_entries.at(from).pinned) {
        return;
    }
    const QString id = m_entries.at(from).key;
    // Find the target position in the pinned list (dropping onto an unpinned app = end).
    int target = m_pinned.indexOf(m_entries.at(to).key);
    if (target < 0) {
        target = m_pinned.size() - 1;
    }
    m_pinned.removeAll(id);
    m_pinned.insert(std::clamp(target, 0, int(m_pinned.size())), id);
    savePinned();
    rebuild();
}

void TasksModel::closeAll(int row)
{
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    for (const QString &u : m_entries.at(row).windows) {
        if (auto *w = WindowManagement::instance()->window(u)) {
            w->requestClose();
        }
    }
}

QVariantList TasksModel::windows(int row) const
{
    QVariantList list;
    if (row < 0 || row >= m_entries.size()) {
        return list;
    }
    for (const QString &u : m_entries.at(row).windows) {
        if (auto *w = WindowManagement::instance()->window(u)) {
            list << QVariantMap{{QStringLiteral("uuid"), u},
                                {QStringLiteral("title"), w->title()},
                                {QStringLiteral("active"), w->isActive()},
                                {QStringLiteral("minimized"), w->isMinimized()},
                                {QStringLiteral("maximized"), w->isMaximized()}};
        }
    }
    return list;
}

void TasksModel::activateWindow(const QString &uuid)
{
    if (auto *w = WindowManagement::instance()->window(uuid)) {
        w->activate();
    }
}

void TasksModel::minimizeWindow(const QString &uuid)
{
    if (auto *w = WindowManagement::instance()->window(uuid)) {
        w->setMinimized(true);
    }
}

void TasksModel::toggleMaximizeWindow(const QString &uuid)
{
    if (auto *w = WindowManagement::instance()->window(uuid)) {
        w->toggleMaximized();
    }
}

void TasksModel::closeWindow(const QString &uuid)
{
    if (auto *w = WindowManagement::instance()->window(uuid)) {
        w->requestClose();
    }
}
