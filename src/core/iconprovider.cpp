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

QPixmap IconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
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
