#include "files.h"

#include <KDesktopFile>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CopyJob>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenFileManagerWindowJob>
#include <KIO/OpenUrlJob>
#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStandardPaths>

Files::Files(QObject *parent)
    : QObject(parent)
{
}

QString Files::desktopDir() const
{
    const QString d = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    QDir().mkpath(d);
    return d;
}

QString Files::iconFor(const QUrl &url) const
{
    const QString path = url.toLocalFile();
    if (KDesktopFile::isDesktopFile(path)) {
        KDesktopFile df(path);
        if (!df.readIcon().isEmpty()) {
            return df.readIcon();
        }
    }
    if (QFileInfo(path).isDir()) {
        if (path == QDir::homePath()) {
            return QStringLiteral("user-home");
        }
        return QStringLiteral("folder");
    }
    return QMimeDatabase().mimeTypeForFile(path).iconName();
}

QString Files::displayName(const QUrl &url) const
{
    const QString path = url.toLocalFile();
    if (KDesktopFile::isDesktopFile(path)) {
        KDesktopFile df(path);
        if (!df.readName().isEmpty()) {
            return df.readName();
        }
    }
    return url.fileName();
}

void Files::open(const QUrl &url)
{
    auto *job = new KIO::OpenUrlJob(url);
    // Executables and untrusted .desktop files: KIO asks the user first.
    job->setShowOpenOrExecuteDialog(true);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void Files::openWith(const QUrl &url)
{
    // An ApplicationLauncherJob without a service shows KIO's "Open With" chooser.
    auto *job = new KIO::ApplicationLauncherJob();
    job->setUrls({url});
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void Files::showInFolder(const QUrl &url)
{
    KIO::highlightInFileManager({url});
}

void Files::trash(const QList<QUrl> &urls)
{
    auto *job = KIO::trash(urls);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void Files::copyTo(const QList<QUrl> &urls, const QUrl &dest)
{
    auto *job = KIO::copy(urls, dest);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void Files::createFolder(const QUrl &parent, const QString &name)
{
    QUrl u = parent;
    u.setPath(u.path() + QLatin1Char('/') + name);
    KIO::mkdir(u)->start();
}

QStringList Files::localPaths(const QList<QUrl> &urls) const
{
    QStringList out;
    for (const QUrl &u : urls) {
        if (u.isLocalFile()) {
            out << u.toLocalFile();
        }
    }
    return out;
}
