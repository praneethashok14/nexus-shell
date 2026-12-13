#pragma once
// Network status and Wi-Fi list for the control centre, through NetworkManager.
// Passwords for new networks are asked by plasma-nm's secret agent (kded module).
#include <QObject>
#include <QQmlEngine>
#include <QTimer>

class Network : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool connected READ connected NOTIFY changed)
    Q_PROPERTY(QString connectionName READ connectionName NOTIFY changed)
    Q_PROPERTY(QString iconName READ iconName NOTIFY changed)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled WRITE setWifiEnabled NOTIFY changed)
    Q_PROPERTY(bool hasWifi READ hasWifi NOTIFY changed)
    Q_PROPERTY(bool airplaneMode READ airplaneMode WRITE setAirplaneMode NOTIFY changed)
    Q_PROPERTY(QVariantList wifiNetworks READ wifiNetworks NOTIFY networksChanged)
public:
    explicit Network(QObject *parent = nullptr);
    bool available() const;
    bool connected() const;
    QString connectionName() const;
    QString iconName() const;
    bool wifiEnabled() const;
    void setWifiEnabled(bool on);
    bool hasWifi() const;
    bool airplaneMode() const;
    void setAirplaneMode(bool on);
    QVariantList wifiNetworks() const;

    Q_INVOKABLE void scan();
    Q_INVOKABLE void connectTo(const QString &ssid);
    Q_INVOKABLE void disconnectWifi();

Q_SIGNALS:
    void changed();
    void networksChanged();

private:
    void hookDevices();
    QTimer m_debounce;
};
