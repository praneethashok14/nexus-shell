#include "hub.h"
#include "launcher.h"

static const QString kHub = QStringLiteral("nexus");

Hub::Hub(QObject *parent)
    : QObject(parent)
{
}

bool Hub::installed() const
{
    return Launcher::hasProgram(kHub);
}

bool Hub::openSearch()
{
    return Launcher::run(kHub, {QStringLiteral("--search")}, QStringLiteral("nexus-cli"));
}

bool Hub::openDashboard(const QString &section)
{
    if (section.isEmpty()) {
        return Launcher::run(kHub, {}, QStringLiteral("nexus-cli"));
    }
    return Launcher::run(kHub, {QStringLiteral("--section"), section}, QStringLiteral("nexus-cli"));
}

bool Hub::ask(const QString &text)
{
    return Launcher::run(kHub, {QStringLiteral("--ask"), text}, QStringLiteral("nexus-cli"));
}

bool Hub::drop(const QStringList &paths)
{
    return Launcher::run(kHub, QStringList{QStringLiteral("--drop")} + paths, QStringLiteral("nexus-cli"));
}
