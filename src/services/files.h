#pragma once
// File helpers for the desktop: icons by MIME type, .desktop launchers,
// opening (KIO, so it asks before running untrusted launchers), trash and copy.
#include <QObject>
#include <QQmlEngine>
#include <QUrl>

class Files : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString desktopDir READ desktopDir CONSTANT)
public:
    explicit Files(QObject *parent = nullptr);
    QString desktopDir() const;

    Q_INVOKABLE QString iconFor(const QUrl &url) const;
    Q_INVOKABLE QString displayName(const QUrl &url) const; // Name= of .desktop files, else the file name
    Q_INVOKABLE void open(const QUrl &url);
    Q_INVOKABLE void openWith(const QUrl &url);
    Q_INVOKABLE void showInFolder(const QUrl &url);
    Q_INVOKABLE void trash(const QList<QUrl> &urls);
    Q_INVOKABLE void copyTo(const QList<QUrl> &urls, const QUrl &dest);
    Q_INVOKABLE void createFolder(const QUrl &parent, const QString &name);
    Q_INVOKABLE QStringList localPaths(const QList<QUrl> &urls) const;
};
