#pragma once
// Volume and microphone for the control centre, through PulseAudio
// (works with PipeWire's pulse server, which CachyOS uses).
#include <QObject>
#include <QPointer>
#include <QQmlEngine>

#include <PulseAudioQt/Sink>
#include <PulseAudioQt/Source>

class Audio : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY changed) // percent, 0-150
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY changed)
    Q_PROPERTY(QString outputName READ outputName NOTIFY changed)
    Q_PROPERTY(bool micAvailable READ micAvailable NOTIFY changed)
    Q_PROPERTY(bool micMuted READ micMuted WRITE setMicMuted NOTIFY changed)
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(QString iconName READ iconName NOTIFY changed)
public:
    explicit Audio(QObject *parent = nullptr);
    bool available() const { return m_sink; }
    int volume() const;
    void setVolume(int percent);
    bool muted() const;
    void setMuted(bool m);
    QString outputName() const;
    bool micAvailable() const { return m_source; }
    bool micMuted() const;
    void setMicMuted(bool m);
    QVariantList outputs() const;
    QString iconName() const;
    Q_INVOKABLE void setDefaultOutput(const QString &name);
    Q_INVOKABLE void step(int deltaPercent);

Q_SIGNALS:
    void changed();

private:
    void track();
    QPointer<PulseAudioQt::Sink> m_sink;
    QPointer<PulseAudioQt::Source> m_source;
};
