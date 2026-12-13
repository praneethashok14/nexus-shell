#include "shellservice.h"
#include "config-nexus.h"
#include "hub.h"

#include <QCoreApplication>

ShellService::ShellService(QObject *parent)
    : QObject(parent)
{
}

QString ShellService::version() const
{
    return QStringLiteral(NEXUS_VERSION);
}

void ShellService::ToggleLauncher()
{
    Hub().openSearch();
}

void ShellService::ShowDashboard(const QString &section)
{
    Hub().openDashboard(section);
}

void ShellService::Quit()
{
    QCoreApplication::quit();
}
