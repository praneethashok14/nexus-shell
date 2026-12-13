#pragma once
// Bluetooth for the control centre (BlueZ through BluezQt): on/off and the
// paired devices. Pairing new devices is left to System Settings (bluedevil).
#include <QObject>
#include <QQmlEngine>

namespace BluezQt { class Manager; }

class Bluetooth : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(int connectedCount READ connectedCount NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
public:
    explicit Bluetooth(QObject *parent = nullptr);
    bool available() const;
    bool enabled() const;
    void setEnabled(bool on);
    int connectedCount() const;
    QVariantList devices() const;
    Q_INVOKABLE void toggleDevice(const QString &address);

Q_SIGNALS:
    void changed();

private:
    void hook();
    BluezQt::Manager *m_manager;
};
