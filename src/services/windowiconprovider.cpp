#include "windowiconprovider.h"
#include "windows.h"

QPixmap WindowIconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QSize s = requestedSize.isValid() ? requestedSize : QSize(32, 32);
    QIcon icon;
    if (auto *w = WindowManagement::instance()->window(id)) {
        icon = w->icon();
    }
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    }
    QPixmap pm = icon.pixmap(s);
    if (pm.isNull()) {
        pm = QPixmap(s);
        pm.fill(Qt::transparent);
    }
    if (size) {
        *size = pm.size();
    }
    return pm;
}
