#include "bluetooth.h"

#include <BluezQt/Adapter>
#include <BluezQt/Device>
#include <BluezQt/InitManagerJob>
#include <BluezQt/Manager>
#include <BluezQt/PendingCall>

Bluetooth::Bluetooth(QObject *parent)
    : QObject(parent)
    , m_manager(new BluezQt::Manager(this))
{
    auto *job = m_manager->init();
    connect(job, &BluezQt::InitManagerJob::result, this, [this] {
        hook();
        Q_EMIT changed();
    });
    job->start();
    connect(m_manager, &BluezQt::Manager::operationalChanged, this, &Bluetooth::changed);
    connect(m_manager, &BluezQt::Manager::bluetoothBlockedChanged, this, &Bluetooth::changed);
    connect(m_manager, &BluezQt::Manager::adapterAdded, this, &Bluetooth::hook);
    connect(m_manager, &BluezQt::Manager::deviceAdded, this, &Bluetooth::hook);
    connect(m_manager, &BluezQt::Manager::deviceRemoved, this, &Bluetooth::changed);
}

void Bluetooth::hook()
{
    for (const auto &a : m_manager->adapters()) {
        connect(a.data(), &BluezQt::Adapter::poweredChanged, this, &Bluetooth::changed, Qt::UniqueConnection);
    }
    for (const auto &d : m_manager->devices()) {
        connect(d.data(), &BluezQt::Device::connectedChanged, this, &Bluetooth::changed, Qt::UniqueConnection);
        connect(d.data(), &BluezQt::Device::pairedChanged, this, &Bluetooth::changed, Qt::UniqueConnection);
        connect(d.data(), &BluezQt::Device::nameChanged, this, &Bluetooth::changed, Qt::UniqueConnection);
    }
    Q_EMIT changed();
}

bool Bluetooth::available() const
{
    return m_manager->isInitialized() && !m_manager->adapters().isEmpty();
}

bool Bluetooth::enabled() const
{
    return available() && m_manager->isBluetoothOperational();
}

void Bluetooth::setEnabled(bool on)
{
    m_manager->setBluetoothBlocked(!on);
    for (const auto &a : m_manager->adapters()) {
        a->setPowered(on);
    }
}

int Bluetooth::connectedCount() const
{
    int n = 0;
    for (const auto &d : m_manager->devices()) {
        n += d->isConnected();
    }
    return n;
}

QVariantList Bluetooth::devices() const
{
    QVariantList out;
    for (const auto &d : m_manager->devices()) {
        if (!d->isPaired()) {
            continue;
        }
        out << QVariantMap{{QStringLiteral("address"), d->address()},
                           {QStringLiteral("name"), d->name()},
                           {QStringLiteral("icon"), d->icon().isEmpty() ? QStringLiteral("preferences-system-bluetooth") : d->icon()},
                           {QStringLiteral("connected"), d->isConnected()}};
    }
    return out;
}

void Bluetooth::toggleDevice(const QString &address)
{
    if (const auto d = m_manager->deviceForAddress(address)) {
        if (d->isConnected()) {
            d->disconnectFromDevice();
        } else {
            d->connectToDevice();
        }
    }
}
