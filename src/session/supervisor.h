#pragma once
// Runs and restarts the session components when systemd isn't managing them
// (no systemd user manager, or a nested test session). Under systemd the same
// job is done by the nexus-*.service units.
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QProcess>
#include <QStringList>

struct Component {
    QString name;
    QString program;
    QStringList args;
    bool critical = false; // the session is unusable without it: warn loudly when it gives up
    QProcess *process = nullptr;
    QList<qint64> crashes; // ms timestamps of recent failures
    bool stopped = false;
};

class Supervisor : public QObject
{
    Q_OBJECT
public:
    explicit Supervisor(QObject *parent = nullptr);
    void add(const Component &c);
    void startAll();
    void stopAll(int timeoutMs = 5000);
    static QString findHelper(const QString &name); // looks in libexec dirs

private:
    void start(int index);
    void onFinished(int index, int code, QProcess::ExitStatus status);
    QList<Component> m_components;
    QElapsedTimer m_clock;
    bool m_stopping = false;
};
