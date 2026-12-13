#include "iconprovider.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QIcon>

IconProvider::IconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap)
{
}

void IconProvider::setupIconTheme()
{
    // With the KDE platform theme Qt already knows the theme; without it, read
    // kdeglobals ourselves so icons still match the rest of the desktop.
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == QLatin1String("hicolor")) {
        const QString theme = KSharedConfig::openConfig(QStringLiteral("kdeglobals"))->group(QStringLiteral("Icons")).readEntry("Theme", QStringLiteral("breeze"));
        QIcon::setThemeName(theme);
    }
    QIcon::setFallbackThemeName(QStringLiteral("hicolor"));
}

void IconProvider::matchDarkMode(bool dark)
{
    const QString current = QIcon::themeName();
    if (current == QLatin1String("breeze") || current == QLatin1String("breeze-dark")) {
        const QString wanted = dark ? QStringLiteral("breeze-dark") : QStringLiteral("breeze");
        if (wanted != current) {
            QIcon::setThemeName(wanted);
        }
    }
}

QPixmap IconProvider::requestPixmap(const QString &rawId, QSize *size, const QSize &requestedSize)
{
    // "name?v=N": N changes when the icon theme does, so QML reloads the image.
    const QString id = rawId.section(QLatin1Char('?'), 0, 0);
    const QSize s = requestedSize.isValid() ? requestedSize : QSize(32, 32);
    QIcon icon = QIcon::fromTheme(id);
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    }
    QPixmap pm = icon.pixmap(s);
    if (pm.isNull()) {
        // No icon theme at all: return an empty image rather than failing.
        pm = QPixmap(s);
        pm.fill(Qt::transparent);
    }
    if (size) {
        *size = pm.size();
    }
    return pm;
}
