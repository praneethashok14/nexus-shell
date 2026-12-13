// nexus-settings: the NEXUS Settings app.
#include "config-nexus.h"
#include "iconprovider.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

// io.github.praneethashok14.nexus.Settings: lets a second start switch pages.
class SettingsService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.praneethashok14.nexus.Settings")
public:
    explicit SettingsService(QObject *root)
        : QObject(root)
        , m_root(root)
    {
    }
public Q_SLOTS:
    void Show(const QString &page)
    {
        QMetaObject::invokeMethod(m_root, "showPage", Q_ARG(QString, page));
    }

private:
    QObject *m_root;
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nexus-settings"));
    app.setApplicationDisplayName(QStringLiteral("NEXUS Settings"));
    app.setApplicationVersion(QStringLiteral(NEXUS_VERSION));
    app.setOrganizationDomain(QStringLiteral("io.github.praneethashok14"));
    app.setDesktopFileName(QStringLiteral("io.github.praneethashok14.nexus.settings"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Nexus/Core/nexus-logo.png")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("NEXUS Settings"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption pageOption(QStringLiteral("page"), QStringLiteral("Page to open: nexus, panel, desktop, notifications, workspaces, system, about."),
                                  QStringLiteral("page"));
    parser.addOption(pageOption);
    parser.process(app);
    const QString page = parser.value(pageOption);

    // One window: a second start just switches the running one to the page.
    auto bus = QDBusConnection::sessionBus();
    const QString service = QStringLiteral("io.github.praneethashok14.nexus.settings");
    if (bus.isConnected()
        && bus.interface()->registerService(service, QDBusConnectionInterface::DontQueueService).value() != QDBusConnectionInterface::ServiceRegistered) {
        auto msg = QDBusMessage::createMethodCall(service, QStringLiteral("/Settings"), QStringLiteral("io.github.praneethashok14.nexus.Settings"),
                                                  QStringLiteral("Show"));
        msg << page;
        bus.call(msg, QDBus::Block, 2000);
        return 0;
    }

    IconProvider::setupIconTheme();
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] {
        QCoreApplication::exit(1);
    }, Qt::QueuedConnection);
    engine.setInitialProperties({{QStringLiteral("startPage"), page}});
    engine.loadFromModule("Nexus.Settings", "Main");

    if (!engine.rootObjects().isEmpty()) {
        QObject *root = engine.rootObjects().constFirst();
        bus.registerObject(QStringLiteral("/Settings"), new SettingsService(root), QDBusConnection::ExportAllSlots);
    }
    return app.exec();
}

#include "main.moc"
