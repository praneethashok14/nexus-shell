#include "apps.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KSycoca>
#include <QFile>
#include <QFileInfo>

Apps *Apps::instance()
{
    static Apps *s = new Apps;
    return s;
}

Apps::Apps()
{
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, [this] {
        m_cache.clear();
        Q_EMIT databaseChanged();
    });
}

static QString stripDesktop(QString id)
{
    if (id.endsWith(QLatin1String(".desktop"))) {
        id.chop(8);
    }
    return id;
}

AppInfo Apps::info(const KService::Ptr &s)
{
    if (!s || !s->isValid()) {
        return {};
    }
    AppInfo a;
    a.id = stripDesktop(s->desktopEntryName().isEmpty() ? s->storageId() : s->storageId());
    a.name = s->name();
    a.icon = s->icon();
    a.genericName = s->genericName();
    for (const KServiceAction &act : s->actions()) {
        if (!act.noDisplay()) {
            a.actions << act.name() + QLatin1Char('|') + act.text() + QLatin1Char('|') + act.icon();
        }
    }
    return a;
}

AppInfo Apps::byId(const QString &desktopId) const
{
    KService::Ptr s = KService::serviceByStorageId(stripDesktop(desktopId));
    if (!s) {
        s = KService::serviceByDesktopName(stripDesktop(desktopId));
    }
    return info(s);
}

static QString exeOfPid(quint32 pid)
{
    if (!pid) {
        return {};
    }
    return QFileInfo(QFile::symLinkTarget(QStringLiteral("/proc/%1/exe").arg(pid))).fileName();
}

KService::Ptr Apps::resolve(const QString &appId, quint32 pid) const
{
    if (!appId.isEmpty()) {
        // 1. app_id is the desktop file id (the Wayland norm): org.kde.dolphin, firefox
        for (const QString &cand : {appId, appId.toLower()}) {
            if (auto s = KService::serviceByStorageId(cand)) {
                return s;
            }
            if (auto s = KService::serviceByDesktopName(cand)) {
                return s;
            }
        }
        // 2. StartupWMClass (X11 apps, Electron, Tauri apps such as NEXUS Hub)
        const auto byClass = KApplicationTrader::query([&appId](const KService::Ptr &s) {
            const QString wm = s->property<QString>(QStringLiteral("StartupWMClass"));
            return !wm.isEmpty() && wm.compare(appId, Qt::CaseInsensitive) == 0;
        });
        if (!byClass.isEmpty()) {
            return byClass.first();
        }
        // 3. reverse-DNS app_id whose last part is the desktop name (org.gnome.Nautilus -> nautilus)
        const QString last = appId.section(QLatin1Char('.'), -1).toLower();
        if (last != appId.toLower()) {
            if (auto s = KService::serviceByDesktopName(last)) {
                return s;
            }
        }
    }
    // 4. the executable of the process
    const QString exe = exeOfPid(pid);
    const QString key = exe.isEmpty() ? appId.toLower() : exe;
    if (!key.isEmpty()) {
        const auto byExec = KApplicationTrader::query([&key](const KService::Ptr &s) {
            const QString e = s->exec().section(QLatin1Char(' '), 0, 0);
            return QFileInfo(e).fileName() == key;
        });
        if (!byExec.isEmpty()) {
            return byExec.first();
        }
    }
    return {};
}

AppInfo Apps::forWindow(const QString &appId, quint32 pid) const
{
    const QString cacheKey = appId + QLatin1Char('|') + (appId.isEmpty() ? QString::number(pid) : QString());
    auto it = m_cache.constFind(cacheKey);
    if (it != m_cache.constEnd()) {
        return it->isEmpty() ? AppInfo{} : byId(*it);
    }
    const AppInfo a = info(resolve(appId, pid));
    m_cache.insert(cacheKey, a.id);
    return a;
}

bool Apps::launch(const QString &desktopId, const QList<QUrl> &urls)
{
    KService::Ptr s = KService::serviceByStorageId(stripDesktop(desktopId));
    if (!s) {
        s = KService::serviceByDesktopName(stripDesktop(desktopId));
    }
    if (!s) {
        return false;
    }
    auto *job = new KIO::ApplicationLauncherJob(s);
    job->setUrls(urls);
    job->start();
    return true;
}

bool Apps::runAction(const QString &desktopId, const QString &action)
{
    KService::Ptr s = KService::serviceByStorageId(stripDesktop(desktopId));
    if (!s) {
        return false;
    }
    for (const KServiceAction &a : s->actions()) {
        if (a.name() == action) {
            auto *job = new KIO::ApplicationLauncherJob(a);
            job->start();
            return true;
        }
    }
    return false;
}

Apps *Apps::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

QString Apps::nameFor(const QString &desktopId) const
{
    const AppInfo a = byId(desktopId);
    return a.valid() ? a.name : desktopId;
}

QString Apps::iconFor(const QString &desktopId) const
{
    const AppInfo a = byId(desktopId);
    return a.valid() && !a.icon.isEmpty() ? a.icon : QStringLiteral("application-x-executable");
}
