#pragma once
// Bridge to NEXUS Hub, which provides Nexus Search (the launcher), the Dashboard,
// the Notch, the Shelf and NEXUS Drop. NEXUS Shell never re-implements these; it
// asks the one running Hub to show them, through the Hub's command line (the
// Hub's single-instance plugin forwards the flags to the running process).
#include <QObject>
#include <QQmlEngine>

class Hub : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool installed READ installed CONSTANT)

public:
    explicit Hub(QObject *parent = nullptr);
    bool installed() const;

    Q_INVOKABLE bool openSearch();
    Q_INVOKABLE bool openDashboard(const QString &section = {});
    Q_INVOKABLE bool ask(const QString &text);
    Q_INVOKABLE bool drop(const QStringList &paths);
};
