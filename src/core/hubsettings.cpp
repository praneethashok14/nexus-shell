#include "hubsettings.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

HubSettings *HubSettings::instance()
{
    static HubSettings *s = new HubSettings;
    return s;
}

QString HubSettings::databasePath()
{
    // Same path the Hub uses (dirs::data_dir()/nexus/nexus.db).
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/nexus/nexus.db");
}

HubSettings::HubSettings(QObject *parent)
    : QObject(parent)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(300);
    connect(&m_debounce, &QTimer::timeout, this, [this] {
        reload();
        rewatch();
    });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce, qOverload<>(&QTimer::start));
    // Until the Hub has created its database there is nothing to watch; look
    // again now and then (cheap: one stat call).
    m_poll.setInterval(15000);
    connect(&m_poll, &QTimer::timeout, this, [this] {
        if (QFileInfo::exists(databasePath())) {
            m_poll.stop();
            reload();
            rewatch();
        }
    });
    reload();
    rewatch();
}

void HubSettings::rewatch()
{
    const QString db = databasePath();
    const QString dir = QFileInfo(db).absolutePath();
    if (!m_watcher.directories().isEmpty()) {
        m_watcher.removePaths(m_watcher.directories());
    }
    if (!m_watcher.files().isEmpty()) {
        m_watcher.removePaths(m_watcher.files());
    }
    // The Hub uses WAL, so commits touch nexus.db-wal first.
    for (const QString &f : {db, db + QStringLiteral("-wal")}) {
        if (QFileInfo::exists(f)) {
            m_watcher.addPath(f);
        }
    }
    if (QFileInfo::exists(dir)) {
        m_watcher.addPath(dir); // notices the db being created later
    }
    if (!QFileInfo::exists(db) && !m_poll.isActive()) {
        m_poll.start();
    }
}

void HubSettings::reload()
{
    const QString path = databasePath();
    QJsonObject app;
    if (QFileInfo::exists(path)) {
        const QString conn = QStringLiteral("nexus-hub-ro-") + QUuid::createUuid().toString(QUuid::Id128);
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            db.setDatabaseName(path);
            db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=200"));
            if (db.open()) {
                QSqlQuery q(db);
                if (q.exec(QStringLiteral("SELECT value FROM settings WHERE key = 'app'")) && q.next()) {
                    app = QJsonDocument::fromJson(q.value(0).toString().toUtf8()).object();
                }
            }
            db.close();
        }
        QSqlDatabase::removeDatabase(conn);
    }
    if (app != m_app) {
        m_app = app;
        Q_EMIT changed();
    }
}

QString HubSettings::theme() const
{
    const QString t = m_app.value(QStringLiteral("theme")).toString();
    return (t == QLatin1String("light") || t == QLatin1String("dark")) ? t : QStringLiteral("system");
}

QString HubSettings::accent() const
{
    const QString a = m_app.value(QStringLiteral("accent")).toString();
    return a.startsWith(QLatin1Char('#')) ? a : QStringLiteral("system");
}

QString HubSettings::density() const
{
    return m_app.value(QStringLiteral("density")).toString() == QLatin1String("compact") ? QStringLiteral("compact") : QStringLiteral("comfortable");
}
