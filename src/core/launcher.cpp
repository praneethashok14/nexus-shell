#include "launcher.h"
#include "config-nexus.h"

#include <KPluginMetaData>

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

Launcher::Launcher(QObject *parent)
    : QObject(parent)
{
}

static bool underSystemd()
{
    // startnexus sets this when the components run as systemd user services.
    return qEnvironmentVariable("NEXUS_SESSION_MODE") == QLatin1String("systemd")
        && !QStandardPaths::findExecutable(QStringLiteral("systemd-run")).isEmpty();
}

bool Launcher::hasProgram(const QString &program)
{
    return !QStandardPaths::findExecutable(program).isEmpty();
}

bool Launcher::run(const QString &program, const QStringList &args, const QString &appId)
{
    if (program.isEmpty() || !hasProgram(program)) {
        qWarning("nexus: cannot start %s: not found", qPrintable(program));
        return false;
    }
    if (underSystemd()) {
        QString id = appId.isEmpty() ? QFileInfo(program).fileName() : appId;
        id.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_.-]")), QStringLiteral("_"));
        const QString unit = QStringLiteral("app-nexus-%1-%2").arg(id).arg(QRandomGenerator::global()->generate(), 8, 16, QLatin1Char('0'));
        QStringList sargs{QStringLiteral("--user"), QStringLiteral("--scope"), QStringLiteral("--quiet"), QStringLiteral("--collect"),
                          QStringLiteral("--slice=app.slice"), QStringLiteral("--unit=") + unit, QStringLiteral("--"), program};
        sargs += args;
        if (QProcess::startDetached(QStringLiteral("systemd-run"), sargs)) {
            return true;
        }
    }
    return QProcess::startDetached(program, args);
}

bool Launcher::openUrl(const QString &url)
{
    return run(QStringLiteral("xdg-open"), {url});
}

QString Launcher::terminal()
{
    // Respect the KDE default terminal if set, then common terminals.
    const QString configured = KSharedConfig::openConfig(QStringLiteral("kdeglobals"))
                                   ->group(QStringLiteral("General"))
                                   .readEntry("TerminalApplication", QString());
    QStringList candidates;
    if (!configured.isEmpty()) {
        candidates << configured.split(QLatin1Char(' ')).first();
    }
    candidates << QStringLiteral("konsole") << QStringLiteral("kitty") << QStringLiteral("alacritty") << QStringLiteral("foot")
               << QStringLiteral("wezterm") << QStringLiteral("ghostty") << QStringLiteral("xterm");
    for (const QString &c : std::as_const(candidates)) {
        if (hasProgram(c)) {
            return c;
        }
    }
    return {};
}

bool Launcher::openTerminal()
{
    const QString t = terminal();
    if (t.isEmpty()) {
        return false;
    }
    QStringList args;
    if (t == QLatin1String("konsole")) {
        args << QStringLiteral("--workdir") << QDir::homePath();
    }
    return run(t, args);
}

bool Launcher::openHome()
{
    return openUrl(QUrl::fromLocalFile(QDir::homePath()).toString());
}

bool Launcher::openSystemSettings(const QString &module)
{
    // Hardware and system pages reuse KDE's modules (they are not Plasma-only).
    if (!module.isEmpty() && hasProgram(QStringLiteral("kcmshell6"))) {
        return run(QStringLiteral("kcmshell6"), {module});
    }
    if (hasProgram(QStringLiteral("systemsettings"))) {
        return run(QStringLiteral("systemsettings"), module.isEmpty() ? QStringList{} : QStringList{module});
    }
    return false;
}

bool Launcher::openNexusSettings(const QString &page)
{
    return run(QStringLiteral(NEXUS_BINDIR "/nexus-settings"), page.isEmpty() ? QStringList{} : QStringList{QStringLiteral("--page"), page},
               QStringLiteral("io.github.praneethashok14.nexus.settings"));
}

bool Launcher::hasSettingsModule(const QString &module)
{
    for (const char *dir : {"plasma/kcms/systemsettings", "plasma/kcms/systemsettings_qwidgets", "plasma/kcms/kinfocenter", "plasma/kcms"}) {
        if (KPluginMetaData::findPluginById(QLatin1String(dir), module).isValid()) {
            return true;
        }
    }
    return false;
}
