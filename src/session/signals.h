#pragma once
#include <QObject>
// Turns SIGTERM/SIGINT/SIGHUP into a Qt signal (self-pipe trick).
class UnixSignals : public QObject
{
    Q_OBJECT
public:
    explicit UnixSignals(QObject *parent = nullptr);
Q_SIGNALS:
    void terminate(int signo);
};
