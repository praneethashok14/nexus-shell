#pragma once
// The NEXUS design tokens for QML, resolved for the current mode.
// Values mirror NEXUS Hub's src/app.css (the source of truth for the NEXUS look);
// tests/check-tokens.py fails if the two drift apart.
#include <QColor>
#include <QObject>
#include <QQmlEngine>

class Theme : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(int iconEpoch READ iconEpoch NOTIFY changed)
    Q_PROPERTY(QString mode READ mode NOTIFY changed)       // Hub setting: system | light | dark
    Q_PROPERTY(QString accentSetting READ accentSetting NOTIFY changed)
    Q_PROPERTY(QString density READ density NOTIFY changed)
    Q_PROPERTY(bool compact READ compact NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentFg READ accentFg NOTIFY changed)
    Q_PROPERTY(QColor bg READ bg NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surface2 READ surface2 NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor muted READ muted NOTIFY changed)
    Q_PROPERTY(QColor hover READ hover NOTIFY changed)
    Q_PROPERTY(QColor danger READ danger CONSTANT)
    Q_PROPERTY(QColor ok READ ok CONSTANT)
    Q_PROPERTY(QColor warn READ warn CONSTANT)
    Q_PROPERTY(int radius READ radius CONSTANT)
    Q_PROPERTY(int pad READ pad NOTIFY changed)
    Q_PROPERTY(int gap READ gap NOTIFY changed)
    Q_PROPERTY(int row READ row NOTIFY changed)
    Q_PROPERTY(int fontSize READ fontSize NOTIFY changed)
    Q_PROPERTY(QString fontFamily READ fontFamily CONSTANT)
    Q_PROPERTY(QString monoFamily READ monoFamily CONSTANT)
    Q_PROPERTY(int animation READ animation CONSTANT)

public:
    explicit Theme(QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    int iconEpoch() const { return m_iconEpoch; }
    QString mode() const;
    QString accentSetting() const;
    QString density() const;
    bool compact() const { return m_compact; }
    QColor accent() const { return m_accent; }
    QColor accentFg() const { return QColor(0xff, 0xff, 0xff); }
    QColor bg() const { return m_dark ? QColor(0x1b1e20) : QColor(0xeff0f1); }
    QColor surface() const { return m_dark ? QColor(0x232629) : QColor(0xffffff); }
    QColor surface2() const { return m_dark ? QColor(0x2a2e32) : QColor(0xf7f7f8); }
    QColor border() const { return m_dark ? QColor(0x3b4045) : QColor(0xd2d4d6); }
    QColor text() const { return m_dark ? QColor(0xfcfcfc) : QColor(0x232629); }
    QColor muted() const { return m_dark ? QColor(0xa1a9b1) : QColor(0x6b7075); }
    QColor hover() const { return m_dark ? QColor(255, 255, 255, 15) : QColor(0, 0, 0, 13); }
    QColor danger() const { return QColor(0xda4453); }
    QColor ok() const { return QColor(0x27ae60); }
    QColor warn() const { return QColor(0xf67400); }
    int radius() const { return 6; }
    int pad() const { return m_compact ? 8 : 12; }
    int gap() const { return m_compact ? 8 : 12; }
    int row() const { return m_compact ? 28 : 34; }
    int fontSize() const { return m_compact ? 13 : 14; }
    QString fontFamily() const;
    QString monoFamily() const;
    int animation() const { return 150; } // ms, short and plain like the Hub

Q_SIGNALS:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void update();
    int m_iconEpoch = 0;
    bool m_dark = false;
    bool m_compact = false;
    QColor m_accent{0x3daee9};
};
