#pragma once
#include <QQuickImageProvider>
// image://window/<uuid>: the icon a window supplied itself (apps without a .desktop file).
class WindowIconProvider : public QQuickImageProvider
{
public:
    WindowIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
    }
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;
};
