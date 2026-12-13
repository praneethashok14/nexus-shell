#include "windows.h"

#include <QDataStream>
#include <QFile>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <fcntl.h>
#include <unistd.h>

using WM = QtWayland::org_kde_plasma_window_management;

PlasmaWindow::PlasmaWindow(const QString &uuid, ::org_kde_plasma_window *object, QObject *parent)
    : QObject(parent)
    , QtWayland::org_kde_plasma_window(object)
    , m_uuid(uuid)
{
}

PlasmaWindow::~PlasmaWindow()
{
    destroy();
}

void PlasmaWindow::activate()
{
    set_state(WM::state_active | WM::state_minimized, WM::state_active);
}

void PlasmaWindow::setMinimized(bool minimized)
{
    set_state(WM::state_minimized, minimized ? WM::state_minimized : 0);
}

void PlasmaWindow::toggleMinimized()
{
    setMinimized(!isMinimized());
}

void PlasmaWindow::toggleMaximized()
{
    set_state(WM::state_maximized, isMaximized() ? 0 : WM::state_maximized);
}

void PlasmaWindow::org_kde_plasma_window_title_changed(const QString &title)
{
    m_title = title;
    Q_EMIT changed();
}

void PlasmaWindow::org_kde_plasma_window_app_id_changed(const QString &app_id)
{
    m_appId = app_id;
    Q_EMIT changed();
}

void PlasmaWindow::org_kde_plasma_window_state_changed(uint32_t flags)
{
    m_state = flags;
    Q_EMIT changed();
}

void PlasmaWindow::org_kde_plasma_window_themed_icon_name_changed(const QString &name)
{
    m_themedIcon = name;
    Q_EMIT changed();
}

void PlasmaWindow::org_kde_plasma_window_pid_changed(uint32_t pid)
{
    m_pid = pid;
    Q_EMIT changed();
}

void PlasmaWindow::org_kde_plasma_window_geometry(int32_t x, int32_t y, uint32_t width, uint32_t height)
{
    m_geometry = QRect(x, y, width, height);
}

void PlasmaWindow::org_kde_plasma_window_virtual_desktop_entered(const QString &id)
{
    if (!m_desktops.contains(id)) {
        m_desktops << id;
        Q_EMIT changed();
    }
}

void PlasmaWindow::org_kde_plasma_window_virtual_desktop_left(const QString &id)
{
    if (m_desktops.removeAll(id)) {
        Q_EMIT changed();
    }
}

void PlasmaWindow::org_kde_plasma_window_unmapped()
{
    Q_EMIT unmappedWindow();
}

void PlasmaWindow::org_kde_plasma_window_initial_state()
{
    m_ready = true;
    fetchIcon();
    Q_EMIT initialized();
}

void PlasmaWindow::org_kde_plasma_window_icon_changed()
{
    fetchIcon();
}

void PlasmaWindow::fetchIcon()
{
    // KWin writes the icon as a serialised QIcon into a pipe.
    int fds[2];
    if (pipe2(fds, O_CLOEXEC) != 0) {
        return;
    }
    get_icon(fds[1]);
    ::close(fds[1]);
    const int readFd = fds[0];
    auto *watcher = new QFutureWatcher<QIcon>(this);
    connect(watcher, &QFutureWatcher<QIcon>::finished, this, [this, watcher] {
        const QIcon icon = watcher->result();
        watcher->deleteLater();
        if (!icon.isNull()) {
            m_icon = icon;
            Q_EMIT changed();
        }
    });
    watcher->setFuture(QtConcurrent::run([readFd]() {
        QFile f;
        QIcon icon;
        if (f.open(readFd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
            QDataStream ds(&f);
            ds >> icon;
        } else {
            ::close(readFd);
        }
        return icon;
    }));
}

// ---------------------------------------------------------------------------

WindowManagement::WindowManagement()
    : QWaylandClientExtensionTemplate<WindowManagement>(16)
{
    initialize();
}

WindowManagement *WindowManagement::instance()
{
    static WindowManagement *s = new WindowManagement;
    return s;
}

QList<PlasmaWindow *> WindowManagement::windows() const
{
    QList<PlasmaWindow *> out;
    for (auto *w : m_windows) {
        if (w->ready()) {
            out << w;
        }
    }
    return out;
}

void WindowManagement::setShowingDesktop(bool show)
{
    if (isActive()) {
        show_desktop(show ? WM::show_desktop_enabled : WM::show_desktop_disabled);
    }
}

void WindowManagement::org_kde_plasma_window_management_show_desktop_changed(uint32_t state)
{
    m_showingDesktop = state == WM::show_desktop_enabled;
    Q_EMIT showingDesktopChanged();
}

void WindowManagement::org_kde_plasma_window_management_window_with_uuid(uint32_t, const QString &uuid)
{
    if (m_windows.contains(uuid)) {
        return;
    }
    auto *w = new PlasmaWindow(uuid, get_window_by_uuid(uuid), this);
    m_windows.insert(uuid, w);
    connect(w, &PlasmaWindow::initialized, this, [this, w] {
        Q_EMIT windowAdded(w);
    });
    connect(w, &PlasmaWindow::changed, this, [this, w] {
        if (w->ready()) {
            Q_EMIT windowChanged(w);
        }
    });
    connect(w, &PlasmaWindow::unmappedWindow, this, [this, w, uuid] {
        m_windows.remove(uuid);
        const bool wasReady = w->ready();
        w->deleteLater();
        if (wasReady) {
            Q_EMIT windowRemoved(uuid);
        }
    });
}

void WindowManagement::org_kde_plasma_window_management_stacking_order_uuid_changed(const QString &uuids)
{
    m_stacking = uuids.split(QLatin1Char(';'), Qt::SkipEmptyParts);
}
