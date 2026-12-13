// nexus-shell: NEXUS desktop shell process.
#include "config-nexus.h"
#include "iconprovider.h"
#include "shellservice.h"
#include "windowiconprovider.h"
#include "notifications.h"
#include "tray.h"

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

int main(int argc, char **argv)
{
    QQuickWindow::setDefaultAlphaBuffer(true);

    // QApplication (not QGuiApplication): KIO shows its "Open With" and
    // "run this launcher?" dialogs as widgets.
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nexus-shell"));
    app.setApplicationVersion(QStringLiteral(NEXUS_VERSION));
    app.setOrganizationDomain(QStringLiteral("io.github.praneethashok14"));
    app.setDesktopFileName(QStringLiteral("io.github.praneethashok14.nexus.shell"));
    app.setQuitOnLastWindowClosed(false); // screens can come and go

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("NEXUS Shell desktop shell"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    if (app.platformName() != QLatin1String("wayland")) {
        qCritical("nexus-shell must run inside a Wayland session (it uses KWin's layer-shell).");
        return 2;
    }

    // One shell per session.
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        if (bus.interface()->registerService(QStringLiteral("org.nexus.Shell"), QDBusConnectionInterface::DontQueueService).value()
            != QDBusConnectionInterface::ServiceRegistered) {
            qCritical("nexus-shell is already running in this session.");
            return 3;
        }
        bus.registerObject(QStringLiteral("/Shell"), ShellService::instance(), QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties);
    } else {
        qWarning("nexus-shell: no session bus; D-Bus features are off.");
    }

    IconProvider::setupIconTheme();
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider);
    engine.addImageProvider(QStringLiteral("window"), new WindowIconProvider);
    engine.addImageProvider(QStringLiteral("tray"), new TrayIconProvider);
    engine.addImageProvider(QStringLiteral("notification"), new NotificationImageProvider);
    // Take org.freedesktop.Notifications right away, not when QML first asks.
    Notifications::instance();
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] {
        QCoreApplication::exit(1);
    }, Qt::QueuedConnection);
    engine.loadFromModule("Nexus.Shell", "Main");
    return app.exec();
}
