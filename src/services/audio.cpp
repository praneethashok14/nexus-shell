#include "audio.h"

#include <PulseAudioQt/Context>
#include <PulseAudioQt/Server>
#include <PulseAudioQt/Sink>
#include <PulseAudioQt/Source>
#include <cmath>

using namespace PulseAudioQt;

Audio::Audio(QObject *parent)
    : QObject(parent)
{
    auto *ctx = Context::instance();
    connect(ctx->server(), &Server::defaultSinkChanged, this, &Audio::track);
    connect(ctx->server(), &Server::defaultSourceChanged, this, &Audio::track);
    connect(ctx, &Context::sinkAdded, this, &Audio::track);
    connect(ctx, &Context::sinkRemoved, this, &Audio::track);
    track();
}

void Audio::track()
{
    if (m_sink) {
        disconnect(m_sink, nullptr, this, nullptr);
    }
    if (m_source) {
        disconnect(m_source, nullptr, this, nullptr);
    }
    m_sink = Context::instance()->server()->defaultSink();
    m_source = Context::instance()->server()->defaultSource();
    for (Device *d : {static_cast<Device *>(m_sink.data()), static_cast<Device *>(m_source.data())}) {
        if (d) {
            connect(d, &Device::volumeChanged, this, &Audio::changed);
            connect(d, &Device::mutedChanged, this, &Audio::changed);
            connect(d, &Device::descriptionChanged, this, &Audio::changed);
        }
    }
    Q_EMIT changed();
}

int Audio::volume() const
{
    return m_sink ? int(std::round(100.0 * m_sink->volume() / normalVolume())) : 0;
}

void Audio::setVolume(int percent)
{
    if (!m_sink) {
        return;
    }
    percent = std::clamp(percent, 0, 150);
    m_sink->setVolume(qint64(percent) * normalVolume() / 100);
    if (percent > 0 && m_sink->isMuted()) {
        m_sink->setMuted(false);
    }
}

void Audio::step(int delta)
{
    setVolume(volume() + delta);
}

bool Audio::muted() const
{
    return m_sink && m_sink->isMuted();
}

void Audio::setMuted(bool m)
{
    if (m_sink) {
        m_sink->setMuted(m);
    }
}

QString Audio::outputName() const
{
    return m_sink ? m_sink->description() : QString();
}

bool Audio::micMuted() const
{
    return m_source && m_source->isMuted();
}

void Audio::setMicMuted(bool m)
{
    if (m_source) {
        m_source->setMuted(m);
    }
}

QVariantList Audio::outputs() const
{
    QVariantList out;
    for (Sink *s : Context::instance()->sinks()) {
        out << QVariantMap{{QStringLiteral("name"), s->name()},
                           {QStringLiteral("label"), s->description()},
                           {QStringLiteral("current"), s == m_sink.data()}};
    }
    return out;
}

void Audio::setDefaultOutput(const QString &name)
{
    for (Sink *s : Context::instance()->sinks()) {
        if (s->name() == name) {
            s->setDefault(true);
        }
    }
}

QString Audio::iconName() const
{
    if (!m_sink) {
        return QStringLiteral("audio-volume-muted");
    }
    const int v = volume();
    if (muted() || v == 0) {
        return QStringLiteral("audio-volume-muted");
    }
    return v < 34 ? QStringLiteral("audio-volume-low") : v < 67 ? QStringLiteral("audio-volume-medium") : QStringLiteral("audio-volume-high");
}
