#include "supervisor.h"
#include "config-nexus.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>

static constexpr int kMaxCrashes = 5;          // within...
static constexpr qint64 kCrashWindowMs = 120000; // ...two minutes, then give up

Supervisor::Supervisor(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
}

QString Supervisor::findHelper(const QString &name)
{
    const QString inPath = QStandardPaths::findExecutable(name);
    if (!inPath.isEmpty()) {
        return inPath;
    }
    // Distros put KDE helpers in different libexec folders.
    const QStringList dirs{QStringLiteral(NEXUS_LIBEXEC_DIR), QStringLiteral("/usr/lib"), QStringLiteral("/usr/libexec"),
                           QStringLiteral("/usr/lib/x86_64-linux-gnu/libexec"), QStringLiteral("/usr/lib/aarch64-linux-gnu/libexec"),
                           QStringLiteral("/usr/lib64/libexec")};
    for (const QString &d : dirs) {
        const QString p = d + QLatin1Char('/') + name;
        if (QFileInfo(p).isExecutable()) {
            return p;
        }
    }
    return {};
}

void Supervisor::add(const Component &c)
{
    m_components.append(c);
}

void Supervisor::startAll()
{
    for (int i = 0; i < m_components.size(); ++i) {
        start(i);
    }
}

void Supervisor::start(int index)
{
    Component &c = m_components[index];
    if (m_stopping || c.stopped) {
        return;
    }
    delete c.process;
    c.process = new QProcess(this);
    c.process->setProcessChannelMode(QProcess::ForwardedChannels);
    c.process->setProgram(c.program);
    c.process->setArguments(c.args);
    connect(c.process, &QProcess::finished, this, [this, index](int code, QProcess::ExitStatus st) {
        onFinished(index, code, st);
    });
    connect(c.process, &QProcess::errorOccurred, this, [this, index](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            qWarning("startnexus: %s failed to start", qPrintable(m_components[index].name));
            onFinished(index, 127, QProcess::CrashExit);
        }
    });
    qInfo("startnexus: starting %s (%s)", qPrintable(c.name), qPrintable(c.program));
    c.process->start();
}

void Supervisor::onFinished(int index, int code, QProcess::ExitStatus status)
{
    Component &c = m_components[index];
    if (m_stopping || c.stopped) {
        return;
    }
    if (status == QProcess::NormalExit && code == 0) {
        qInfo("startnexus: %s exited normally", qPrintable(c.name));
        c.stopped = true;
        return;
    }
    const qint64 now = m_clock.elapsed();
    c.crashes.append(now);
    while (!c.crashes.isEmpty() && now - c.crashes.first() > kCrashWindowMs) {
        c.crashes.removeFirst();
    }
    if (c.crashes.size() >= kMaxCrashes) {
        c.stopped = true;
        if (c.critical) {
            qCritical("startnexus: %s keeps failing; giving up. The session stays up so open apps keep running.", qPrintable(c.name));
        } else {
            qWarning("startnexus: %s keeps failing; giving up on it.", qPrintable(c.name));
        }
        return;
    }
    const int delay = 500 * (1 << (c.crashes.size() - 1)); // 0.5s, 1s, 2s, 4s
    qWarning("startnexus: %s stopped (code %d, %s); restarting in %d ms", qPrintable(c.name), code,
             status == QProcess::CrashExit ? "crash" : "exit", delay);
    QTimer::singleShot(delay, this, [this, index] {
        start(index);
    });
}

void Supervisor::stopAll(int timeoutMs)
{
    m_stopping = true;
    for (auto &c : m_components) {
        if (c.process && c.process->state() != QProcess::NotRunning) {
            c.process->terminate();
        }
    }
    for (auto &c : m_components) {
        if (c.process && c.process->state() != QProcess::NotRunning && !c.process->waitForFinished(timeoutMs)) {
            c.process->kill();
            c.process->waitForFinished(1000);
        }
    }
}
