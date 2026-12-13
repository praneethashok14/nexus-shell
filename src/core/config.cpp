#include "config.h"

#include <KConfigGroup>
#include <QUrl>

static ShellConfig *s_instance = nullptr;

ShellConfig::ShellConfig(QObject *parent)
    : QObject(parent)
    , m_config(KSharedConfig::openConfig(QStringLiteral("nexus/shellrc"), KConfig::NoGlobals))
{
    // KConfigWatcher sees changes written by NEXUS Settings (or any KConfig writer
    // that uses notify) without polling.
    m_watcher = KConfigWatcher::create(m_config);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this] {
        Q_EMIT changed();
    });
}

ShellConfig *ShellConfig::instance()
{
    if (!s_instance) {
        s_instance = new ShellConfig;
    }
    return s_instance;
}

ShellConfig *ShellConfig::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instance();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

QString ShellConfig::panelEdge() const
{
    const QString e = m_config->group(QStringLiteral("Panel")).readEntry("Edge", QStringLiteral("bottom"));
    static const QStringList ok{QStringLiteral("bottom"), QStringLiteral("top"), QStringLiteral("left"), QStringLiteral("right")};
    return ok.contains(e) ? e : QStringLiteral("bottom");
}

int ShellConfig::panelSize() const
{
    return std::clamp(m_config->group(QStringLiteral("Panel")).readEntry("Size", 44), 32, 96);
}

QString ShellConfig::wallpaper() const
{
    const QString p = m_config->group(QStringLiteral("Desktop")).readEntry("Wallpaper", QString());
    if (p.isEmpty()) {
        return {};
    }
    return p.startsWith(QLatin1Char('/')) ? QUrl::fromLocalFile(p).toString() : p;
}

QString ShellConfig::wallpaperColor() const
{
    return m_config->group(QStringLiteral("Desktop")).readEntry("WallpaperColor", QString());
}

bool ShellConfig::showSeconds() const
{
    return m_config->group(QStringLiteral("Clock")).readEntry("ShowSeconds", false);
}

void ShellConfig::setValue(const QString &group, const QString &key, const QVariant &value)
{
    KConfigGroup g = m_config->group(group);
    g.writeEntry(key, value, KConfig::Notify);
    m_config->sync();
    Q_EMIT changed();
}

bool ShellConfig::panelSearch() const
{
    return m_config->group(QStringLiteral("Panel")).readEntry("ShowSearch", true);
}

bool ShellConfig::panelWorkspaces() const
{
    return m_config->group(QStringLiteral("Panel")).readEntry("ShowWorkspaces", true);
}

bool ShellConfig::desktopIcons() const
{
    return m_config->group(QStringLiteral("Desktop")).readEntry("ShowIcons", true);
}

QVariant ShellConfig::value(const QString &group, const QString &key, const QVariant &defaultValue) const
{
    const KConfigGroup g = m_config->group(group);
    if (!g.hasKey(key)) {
        return defaultValue;
    }
    switch (defaultValue.typeId()) {
    case QMetaType::Bool:
        return g.readEntry(key, defaultValue.toBool());
    case QMetaType::Int:
    case QMetaType::Double:
        return g.readEntry(key, defaultValue.toInt());
    default:
        return g.readEntry(key, QString());
    }
}

QStringList ShellConfig::list(const QString &group, const QString &key) const
{
    return m_config->group(group).readEntry(key, QStringList());
}

void ShellConfig::setList(const QString &group, const QString &key, const QStringList &value)
{
    KConfigGroup g = m_config->group(group);
    g.writeEntry(key, value, KConfig::Notify);
    m_config->sync();
    Q_EMIT changed();
}

void ShellConfig::reset(const QString &group, const QString &key)
{
    KConfigGroup g = m_config->group(group);
    g.deleteEntry(key, KConfig::Notify);
    m_config->sync();
    Q_EMIT changed();
}
