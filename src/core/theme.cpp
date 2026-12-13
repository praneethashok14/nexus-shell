#include "theme.h"
#include "hubsettings.h"
#include "iconprovider.h"

#include <QIcon>

#include <QEvent>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>

Theme::Theme(QObject *parent)
    : QObject(parent)
{
    connect(HubSettings::instance(), &HubSettings::changed, this, &Theme::update);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Theme::update);
    qGuiApp->installEventFilter(this);
    update();
}

bool Theme::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qGuiApp && event->type() == QEvent::ApplicationPaletteChange) {
        update();
    }
    return QObject::eventFilter(watched, event);
}

static bool systemIsDark()
{
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme != Qt::ColorScheme::Unknown) {
        return scheme == Qt::ColorScheme::Dark;
    }
    // No platform theme told us: judge by the window colour.
    return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
}

void Theme::update()
{
    auto *hub = HubSettings::instance();
    const QString t = hub->theme();
    const bool dark = t == QLatin1String("dark") || (t == QLatin1String("system") && systemIsDark());
    const bool compact = hub->density() == QLatin1String("compact");

    QColor accent(0x3daee9); // Hub default (Breeze blue)
    const QString a = hub->accent();
    if (a.startsWith(QLatin1Char('#')) && QColor::isValidColorName(a)) {
        accent = QColor::fromString(a);
    } else {
        const QColor hl = QGuiApplication::palette().color(QPalette::Highlight);
        if (hl.isValid() && hl.saturation() > 40) {
            accent = hl;
        }
    }

    const QString iconsBefore = QIcon::themeName();
    IconProvider::matchDarkMode(dark);
    const bool iconsChanged = QIcon::themeName() != iconsBefore;
    if (iconsChanged) {
        ++m_iconEpoch;
    }

    if (dark != m_dark || compact != m_compact || accent != m_accent || iconsChanged) {
        m_dark = dark;
        m_compact = compact;
        m_accent = accent;
        Q_EMIT changed();
    }
}

QString Theme::fontFamily() const
{
    // app.css: system-ui, "Noto Sans", "Segoe UI", sans-serif
    return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
}

QString Theme::monoFamily() const
{
    // app.css: "Hack", "JetBrains Mono", "DejaVu Sans Mono", monospace
    for (const auto &f : {QStringLiteral("Hack"), QStringLiteral("JetBrains Mono"), QStringLiteral("DejaVu Sans Mono")}) {
        if (QFontDatabase::hasFamily(f)) {
            return f;
        }
    }
    return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
}

QString Theme::mode() const
{
    return HubSettings::instance()->theme();
}

QString Theme::accentSetting() const
{
    return HubSettings::instance()->accent();
}

QString Theme::density() const
{
    return HubSettings::instance()->density();
}
