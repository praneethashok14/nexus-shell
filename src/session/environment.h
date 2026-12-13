#pragma once
#include <QStringList>

namespace NexusEnv
{
struct Options {
    bool nested = false;
};
// Sets up the process environment for a NEXUS session. Only this session's
// processes see it; nothing is written to the user's config.
void setup(const Options &opts);
// Pushes the given variables to the D-Bus activation environment and (if
// present) the systemd user manager, so services started later inherit them.
bool sync(const QStringList &names, bool systemd);
// Removes session variables from the systemd user manager after logout.
void unsetSystemd(const QStringList &names);
// Variables that describe the session; synced at start and removed at the end.
QStringList sessionVariables();
// Every variable of this process except shell bookkeeping ones, like Plasma does.
// KWin needs XDG_SESSION_ID/XDG_SEAT/XDG_VTNR from the login session to take
// control of the seat when it runs as a systemd user service.
QStringList loginEnvironmentNames();
}
