#pragma once
// image://icon/<name> for QML: icons from the user's icon theme.
#include <QQuickImageProvider>

class IconProvider : public QQuickImageProvider
{
public:
    IconProvider();
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;
    static void setupIconTheme();
    // Breeze / Breeze Dark follow NEXUS's light or dark mode (the Hub setting), so
    // monochrome icons stay visible. Other icon themes are left alone.
    static void matchDarkMode(bool dark);
};
