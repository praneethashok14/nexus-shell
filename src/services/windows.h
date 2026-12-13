#pragma once
// Live list of toplevel windows from KWin (org_kde_plasma_window_management).
// KWin only grants this protocol to nexus-shell because its .desktop file asks
// for it (X-KDE-Wayland-Interfaces).
#include <QHash>
#include <QIcon>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include "qwayland-plasma-window-management.h"

class WindowManagement;

class PlasmaWindow : public QObject, public QtWayland::org_kde_plasma_window
{
    Q_OBJECT
public:
    PlasmaWindow(const QString &uuid, ::org_kde_plasma_window *object, QObject *parent);
    ~PlasmaWindow() override;

    QString uuid() const { return m_uuid; }
    QString title() const { return m_title; }
    QString appId() const { return m_appId; }
    QString themedIcon() const { return m_themedIcon; }
    QIcon icon() const { return m_icon; }
    quint32 pid() const { return m_pid; }
    quint32 state() const { return m_state; }
    QStringList desktops() const { return m_desktops; }
    QRect geometry() const { return m_geometry; }
    bool ready() const { return m_ready; }
    bool isActive() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_ACTIVE; }
    bool isMinimized() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_MINIMIZED; }
    bool isMaximized() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_MAXIMIZED; }
    bool demandsAttention() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_DEMANDS_ATTENTION; }
    bool skipTaskbar() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_SKIPTASKBAR; }
    bool onAllDesktops() const { return m_state & ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_ON_ALL_DESKTOPS; }

    void activate();
    void toggleMinimized();
    void setMinimized(bool minimized);
    void toggleMaximized();
    void requestClose() { close(); }
    void enterDesktop(const QString &id) { request_enter_virtual_desktop(id); }

Q_SIGNALS:
    void changed();
    void initialized();
    void unmappedWindow();

protected:
    void org_kde_plasma_window_title_changed(const QString &title) override;
    void org_kde_plasma_window_app_id_changed(const QString &app_id) override;
    void org_kde_plasma_window_state_changed(uint32_t flags) override;
    void org_kde_plasma_window_themed_icon_name_changed(const QString &name) override;
    void org_kde_plasma_window_unmapped() override;
    void org_kde_plasma_window_initial_state() override;
    void org_kde_plasma_window_pid_changed(uint32_t pid) override;
    void org_kde_plasma_window_icon_changed() override;
    void org_kde_plasma_window_geometry(int32_t x, int32_t y, uint32_t width, uint32_t height) override;
    void org_kde_plasma_window_virtual_desktop_entered(const QString &id) override;
    void org_kde_plasma_window_virtual_desktop_left(const QString &id) override;

private:
    void fetchIcon();
    QString m_uuid, m_title, m_appId, m_themedIcon;
    QIcon m_icon;
    quint32 m_pid = 0;
    quint32 m_state = 0;
    QStringList m_desktops;
    QRect m_geometry;
    bool m_ready = false;
};

class WindowManagement : public QWaylandClientExtensionTemplate<WindowManagement>, public QtWayland::org_kde_plasma_window_management
{
    Q_OBJECT
public:
    static WindowManagement *instance();
    QList<PlasmaWindow *> windows() const;
    PlasmaWindow *window(const QString &uuid) const { return m_windows.value(uuid); }
    bool showingDesktop() const { return m_showingDesktop; }
    void setShowingDesktop(bool show);
    QStringList stackingOrder() const { return m_stacking; }

Q_SIGNALS:
    void windowAdded(PlasmaWindow *window);
    void windowRemoved(const QString &uuid);
    void windowChanged(PlasmaWindow *window);
    void showingDesktopChanged();

protected:
    void org_kde_plasma_window_management_show_desktop_changed(uint32_t state) override;
    void org_kde_plasma_window_management_window_with_uuid(uint32_t id, const QString &uuid) override;
    void org_kde_plasma_window_management_stacking_order_uuid_changed(const QString &uuids) override;

private:
    WindowManagement();
    QHash<QString, PlasmaWindow *> m_windows;
    QStringList m_stacking;
    bool m_showingDesktop = false;
};
