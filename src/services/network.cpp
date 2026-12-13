#include "network.h"

#include <NetworkManagerQt/AccessPoint>
#include <NetworkManagerQt/ActiveConnection>
#include <NetworkManagerQt/Connection>
#include <NetworkManagerQt/ConnectionSettings>
#include <NetworkManagerQt/Manager>
#include <NetworkManagerQt/Settings>
#include <NetworkManagerQt/WirelessDevice>
#include <NetworkManagerQt/WirelessNetwork>
#include <NetworkManagerQt/WirelessSetting>

#include <QDBusConnection>
#include <QDBusConnectionInterface>

static NetworkManager::WirelessDevice::Ptr wifiDevice()
{
    for (const auto &d : NetworkManager::networkInterfaces()) {
        if (d->type() == NetworkManager::Device::Wifi && d->managed()) {
            return d.objectCast<NetworkManager::WirelessDevice>();
        }
    }
    return {};
}

Network::Network(QObject *parent)
    : QObject(parent)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(150);
    connect(&m_debounce, &QTimer::timeout, this, [this] {
        Q_EMIT changed();
        Q_EMIT networksChanged();
    });
    auto *n = NetworkManager::notifier();
    connect(n, &NetworkManager::Notifier::primaryConnectionChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(n, &NetworkManager::Notifier::connectivityChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(n, &NetworkManager::Notifier::wirelessEnabledChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(n, &NetworkManager::Notifier::statusChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(n, &NetworkManager::Notifier::serviceAppeared, this, &Network::hookDevices);
    connect(n, &NetworkManager::Notifier::deviceAdded, this, &Network::hookDevices);
    hookDevices();
}

void Network::hookDevices()
{
    for (const auto &d : NetworkManager::networkInterfaces()) {
        connect(d.data(), &NetworkManager::Device::stateChanged, &m_debounce, qOverload<>(&QTimer::start), Qt::UniqueConnection);
        if (auto w = d.objectCast<NetworkManager::WirelessDevice>()) {
            connect(w.data(), &NetworkManager::WirelessDevice::networkAppeared, &m_debounce, qOverload<>(&QTimer::start), Qt::UniqueConnection);
            connect(w.data(), &NetworkManager::WirelessDevice::networkDisappeared, &m_debounce, qOverload<>(&QTimer::start), Qt::UniqueConnection);
            connect(w.data(), &NetworkManager::WirelessDevice::activeAccessPointChanged, &m_debounce, qOverload<>(&QTimer::start),
                    Qt::UniqueConnection);
        }
    }
    m_debounce.start();
}

bool Network::available() const
{
    return QDBusConnection::systemBus().interface()->isServiceRegistered(QStringLiteral("org.freedesktop.NetworkManager"));
}

bool Network::connected() const
{
    return NetworkManager::status() == NetworkManager::Connected || NetworkManager::status() == NetworkManager::ConnectedSiteOnly;
}

QString Network::connectionName() const
{
    const auto ac = NetworkManager::primaryConnection();
    return ac ? ac->id() : QString();
}

QString Network::iconName() const
{
    if (!available()) {
        return QStringLiteral("network-offline");
    }
    const auto ac = NetworkManager::primaryConnection();
    if (!ac || !connected()) {
        return NetworkManager::isWirelessEnabled() ? QStringLiteral("network-wireless-disconnected") : QStringLiteral("network-offline");
    }
    if (ac->type() == NetworkManager::ConnectionSettings::Wireless) {
        int strength = 0;
        if (auto w = wifiDevice(); w && w->activeAccessPoint()) {
            strength = w->activeAccessPoint()->signalStrength();
        }
        const char *level = strength >= 80 ? "100" : strength >= 55 ? "80" : strength >= 30 ? "60" : strength >= 15 ? "40" : "20";
        return QStringLiteral("network-wireless-connected-%1").arg(QLatin1String(level));
    }
    if (ac->vpn()) {
        return QStringLiteral("network-vpn");
    }
    return QStringLiteral("network-wired-activated");
}

bool Network::wifiEnabled() const
{
    return NetworkManager::isWirelessEnabled();
}

void Network::setWifiEnabled(bool on)
{
    NetworkManager::setWirelessEnabled(on);
}

bool Network::hasWifi() const
{
    return !wifiDevice().isNull();
}

bool Network::airplaneMode() const
{
    return !NetworkManager::isWirelessEnabled() && !NetworkManager::isWwanEnabled();
}

void Network::setAirplaneMode(bool on)
{
    NetworkManager::setWirelessEnabled(!on);
    NetworkManager::setWwanEnabled(!on);
}

QVariantList Network::wifiNetworks() const
{
    QVariantList out;
    const auto dev = wifiDevice();
    if (!dev || !NetworkManager::isWirelessEnabled()) {
        return out;
    }
    QSet<QString> known;
    for (const auto &c : NetworkManager::listConnections()) {
        if (c->settings()->connectionType() == NetworkManager::ConnectionSettings::Wireless) {
            const auto ws = c->settings()->setting(NetworkManager::Setting::Wireless).staticCast<NetworkManager::WirelessSetting>();
            known.insert(QString::fromUtf8(ws->ssid()));
        }
    }
    const QString active = dev->activeAccessPoint() ? dev->activeAccessPoint()->ssid() : QString();
    QList<NetworkManager::WirelessNetwork::Ptr> nets = dev->networks();
    std::sort(nets.begin(), nets.end(), [](const auto &a, const auto &b) {
        return a->signalStrength() > b->signalStrength();
    });
    for (const auto &net : nets) {
        if (net->ssid().isEmpty()) {
            continue;
        }
        const auto ap = net->referenceAccessPoint();
        const bool secure = ap && (ap->capabilities() & NetworkManager::AccessPoint::Privacy || ap->wpaFlags() || ap->rsnFlags());
        out << QVariantMap{{QStringLiteral("ssid"), net->ssid()},
                           {QStringLiteral("strength"), net->signalStrength()},
                           {QStringLiteral("secure"), secure},
                           {QStringLiteral("known"), known.contains(net->ssid())},
                           {QStringLiteral("active"), net->ssid() == active}};
        if (out.size() >= 12) {
            break;
        }
    }
    return out;
}

void Network::scan()
{
    if (auto dev = wifiDevice()) {
        dev->requestScan();
    }
}

void Network::connectTo(const QString &ssid)
{
    const auto dev = wifiDevice();
    if (!dev) {
        return;
    }
    for (const auto &c : NetworkManager::listConnections()) {
        if (c->settings()->connectionType() == NetworkManager::ConnectionSettings::Wireless) {
            const auto ws = c->settings()->setting(NetworkManager::Setting::Wireless).staticCast<NetworkManager::WirelessSetting>();
            if (QString::fromUtf8(ws->ssid()) == ssid) {
                NetworkManager::activateConnection(c->path(), dev->uni(), QString());
                return;
            }
        }
    }
    // New network: NetworkManager fills in the settings from the access point and
    // asks the session's secret agent (plasma-nm) for the password.
    const auto net = dev->findNetwork(ssid);
    if (net && net->referenceAccessPoint()) {
        NetworkManager::addAndActivateConnection(NMVariantMapMap(), dev->uni(), net->referenceAccessPoint()->uni());
    }
}

void Network::disconnectWifi()
{
    if (auto dev = wifiDevice()) {
        dev->disconnectInterface();
    }
}
