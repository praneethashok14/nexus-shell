#pragma once
// Starts programs for the shell. Each program gets its own systemd scope when the
// session runs under systemd, so restarting a shell component never kills the
// apps it launched.
#include <QObject>
#include <QQmlEngine>

class Launcher : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Launcher(QObject *parent = nullptr);

    Q_INVOKABLE static bool run(const QString &program, const QStringList &args = {}, const QString &appId = {});
    Q_INVOKABLE static bool openUrl(const QString &url);
    Q_INVOKABLE static bool openTerminal();
    Q_INVOKABLE static bool openHome();
    Q_INVOKABLE static bool openSystemSettings(const QString &module = {});
    Q_INVOKABLE static bool openNexusSettings(const QString &page = {});
    Q_INVOKABLE static bool hasSettingsModule(const QString &module);
    Q_INVOKABLE static bool hasProgram(const QString &program);
    Q_INVOKABLE static QString terminal();
};
