#include "power.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDBusArgument>
#include <Solid/Battery>
#include <Solid/Device>
#include <Solid/DeviceNotifier>

static const QString kBright = QStringLiteral("org.kde.ScreenBrightness");
static const QString kPpd = QStringLiteral("net.hadess.PowerProfiles");

static QVariant getProperty(QDBusConnection bus, const QString &service, const QString &path, const QString &iface, const QString &name)
{
    auto msg = QDBusMessage::createMethodCall(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    msg << iface << name;
    QDBusReply<QDBusVariant> r = bus.call(msg, QDBus::Block, 500);
    return r.isValid() ? r.value().variant() : QVariant();
}

Power::Power(QObject *parent)
    : QObject(parent)
{
    connect(Solid::DeviceNotifier::instance(), &Solid::DeviceNotifier::deviceAdded, this, &Power::updateBattery);
    connect(Solid::DeviceNotifier::instance(), &Solid::DeviceNotifier::deviceRemoved, this, &Power::updateBattery);
    updateBattery();

    auto session = QDBusConnection::sessionBus();
    auto *w = new QDBusServiceWatcher(kBright, session, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(w, &QDBusServiceWatcher::serviceOwnerChanged, this, &Power::findDisplay);
    session.connect(kBright, QStringLiteral("/org/kde/ScreenBrightness"), kBright, QStringLiteral("BrightnessChanged"), this,
                    SLOT(onBrightnessChanged(QString, int)));
    session.connect(kBright, QStringLiteral("/org/kde/ScreenBrightness"), kBright, QStringLiteral("BrightnessRangeChanged"), this,
                    SLOT(onRangeChanged(QString, int, int)));
    findDisplay();

    auto system = QDBusConnection::systemBus();
    system.connect(kPpd, QStringLiteral("/net/hadess/PowerProfiles"), QStringLiteral("org.freedesktop.DBus.Properties"),
                   QStringLiteral("PropertiesChanged"), this, SLOT(onProfilesChanged(QString, QVariantMap)));
    readProfiles();
    system.connect(QStringLiteral("org.freedesktop.UPower"), QStringLiteral("/org/freedesktop/UPower"), QStringLiteral("org.freedesktop.DBus.Properties"),
                   QStringLiteral("PropertiesChanged"), this, SLOT(onUPowerChanged()));
}

void Power::onUPowerChanged()
{
    updateBattery();
}

void Power::updateBattery()
{
    m_hasBattery = false;
    int total = 0, count = 0;
    bool charging = false;
    for (const Solid::Device &d : Solid::Device::listFromType(Solid::DeviceInterface::Battery)) {
        auto *b = d.as<Solid::Battery>();
        if (!b || b->type() != Solid::Battery::PrimaryBattery || !b->isPowerSupply()) {
            continue;
        }
        connect(b, &Solid::Battery::chargePercentChanged, this, &Power::updateBattery, Qt::UniqueConnection);
        connect(b, &Solid::Battery::chargeStateChanged, this, &Power::updateBattery, Qt::UniqueConnection);
        m_hasBattery = true;
        total += b->chargePercent();
        ++count;
        charging |= b->chargeState() == Solid::Battery::Charging;
    }
    m_percent = count ? total / count : 0;
    m_charging = charging;
    // UPower knows whether we run on battery (Solid has no AC adapter type in KF6).
    const QVariant onBattery = getProperty(QDBusConnection::systemBus(), QStringLiteral("org.freedesktop.UPower"),
                                           QStringLiteral("/org/freedesktop/UPower"), QStringLiteral("org.freedesktop.UPower"),
                                           QStringLiteral("OnBattery"));
    m_plugged = !m_hasBattery || (onBattery.isValid() && !onBattery.toBool());
    Q_EMIT batteryChanged();
}

QString Power::batteryIcon() const
{
    const int level = std::clamp((m_percent + 5) / 10 * 10, 0, 100);
    return QStringLiteral("battery-%1%2").arg(level, 3, 10, QLatin1Char('0')).arg(m_charging || m_plugged ? QStringLiteral("-charging") : QString());
}

void Power::findDisplay()
{
    m_display.clear();
    auto bus = QDBusConnection::sessionBus();
    const QStringList names = getProperty(bus, kBright, QStringLiteral("/org/kde/ScreenBrightness"), kBright, QStringLiteral("DisplaysDBusNames")).toStringList();
    // Prefer the built-in panel; otherwise the first display that supports it.
    for (const QString &n : names) {
        const QString path = QStringLiteral("/org/kde/ScreenBrightness/") + n;
        if (m_display.isEmpty() || getProperty(bus, kBright, path, kBright + QStringLiteral(".Display"), QStringLiteral("IsInternal")).toBool()) {
            m_display = n;
        }
    }
    if (!m_display.isEmpty()) {
        const QString path = QStringLiteral("/org/kde/ScreenBrightness/") + m_display;
        m_brightMax = getProperty(bus, kBright, path, kBright + QStringLiteral(".Display"), QStringLiteral("MaxBrightness")).toInt();
        m_bright = getProperty(bus, kBright, path, kBright + QStringLiteral(".Display"), QStringLiteral("Brightness")).toInt();
    }
    Q_EMIT brightnessChanged();
}

int Power::brightness() const
{
    return m_brightMax > 0 ? qRound(100.0 * m_bright / m_brightMax) : 0;
}

void Power::setBrightness(int percent)
{
    if (m_display.isEmpty() || m_brightMax <= 0) {
        return;
    }
    percent = std::clamp(percent, 1, 100);
    auto msg = QDBusMessage::createMethodCall(kBright, QStringLiteral("/org/kde/ScreenBrightness/") + m_display, kBright + QStringLiteral(".Display"),
                                              QStringLiteral("SetBrightnessWithContext"));
    msg << int(qRound(percent * m_brightMax / 100.0)) << 1u /* suppress OSD */ << QStringLiteral("nexus-shell");
    QDBusConnection::sessionBus().asyncCall(msg);
}

void Power::onBrightnessChanged(const QString &display, int value)
{
    if (display == m_display) {
        m_bright = value;
        Q_EMIT brightnessChanged();
    }
}

void Power::onRangeChanged(const QString &display, int max, int value)
{
    if (display == m_display) {
        m_brightMax = max;
        m_bright = value;
        Q_EMIT brightnessChanged();
    }
}

void Power::readProfiles()
{
    auto bus = QDBusConnection::systemBus();
    m_profile = getProperty(bus, kPpd, QStringLiteral("/net/hadess/PowerProfiles"), kPpd, QStringLiteral("ActiveProfile")).toString();
    m_profiles.clear();
    const QVariant v = getProperty(bus, kPpd, QStringLiteral("/net/hadess/PowerProfiles"), kPpd, QStringLiteral("Profiles"));
    // aa{sv}
    const QDBusArgument arg = v.value<QDBusArgument>();
    if (arg.currentType() == QDBusArgument::ArrayType) {
        arg.beginArray();
        while (!arg.atEnd()) {
            QVariantMap m;
            arg >> m;
            m_profiles << m.value(QStringLiteral("Profile")).toString();
        }
        arg.endArray();
    }
    Q_EMIT profileChanged();
}

void Power::onProfilesChanged(const QString &iface, const QVariantMap &)
{
    if (iface == kPpd) {
        readProfiles();
    }
}

void Power::setProfile(const QString &p)
{
    auto msg = QDBusMessage::createMethodCall(kPpd, QStringLiteral("/net/hadess/PowerProfiles"), QStringLiteral("org.freedesktop.DBus.Properties"),
                                              QStringLiteral("Set"));
    msg << kPpd << QStringLiteral("ActiveProfile") << QVariant::fromValue(QDBusVariant(p));
    QDBusConnection::systemBus().asyncCall(msg);
}
