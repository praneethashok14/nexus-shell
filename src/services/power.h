#pragma once
// Battery (Solid/UPower), screen brightness (PowerDevil's org.kde.ScreenBrightness)
// and power profiles (power-profiles-daemon) for the panel and control centre.
#include <QObject>
#include <QQmlEngine>

class Power : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool hasBattery READ hasBattery NOTIFY batteryChanged)
    Q_PROPERTY(int percent READ percent NOTIFY batteryChanged)
    Q_PROPERTY(bool charging READ charging NOTIFY batteryChanged)
    Q_PROPERTY(bool pluggedIn READ pluggedIn NOTIFY batteryChanged)
    Q_PROPERTY(QString batteryIcon READ batteryIcon NOTIFY batteryChanged)
    Q_PROPERTY(bool hasBrightness READ hasBrightness NOTIFY brightnessChanged)
    Q_PROPERTY(int brightness READ brightness WRITE setBrightness NOTIFY brightnessChanged) // percent
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY profileChanged)
    Q_PROPERTY(QString profile READ profile WRITE setProfile NOTIFY profileChanged)
public:
    explicit Power(QObject *parent = nullptr);
    bool hasBattery() const { return m_hasBattery; }
    int percent() const { return m_percent; }
    bool charging() const { return m_charging; }
    bool pluggedIn() const { return m_plugged; }
    QString batteryIcon() const;
    bool hasBrightness() const { return !m_display.isEmpty(); }
    int brightness() const;
    void setBrightness(int percent);
    QStringList profiles() const { return m_profiles; }
    QString profile() const { return m_profile; }
    void setProfile(const QString &p);

Q_SIGNALS:
    void batteryChanged();
    void brightnessChanged();
    void profileChanged();

private Q_SLOTS:
    void onBrightnessChanged(const QString &display, int value);
    void onRangeChanged(const QString &display, int max, int value);
    void onProfilesChanged(const QString &iface, const QVariantMap &changed);
    void onUPowerChanged();

private:
    void updateBattery();
    void findDisplay();
    void readProfiles();
    bool m_hasBattery = false, m_charging = false, m_plugged = true;
    int m_percent = 0;
    QString m_display;
    int m_bright = 0, m_brightMax = 0;
    QStringList m_profiles;
    QString m_profile;
};
