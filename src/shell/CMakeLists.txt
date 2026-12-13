# nexus-shell: the desktop shell process (panels, desktop surfaces; later the
# notification center, workspace overview and the rest). One process for all
# screens; KWin restarts are survived through QT_WAYLAND_RECONNECT.
qt6_add_executable(nexus-shell
    main.cpp
    shellservice.cpp shellservice.h
)
qt6_add_qml_module(nexus-shell
    URI Nexus.Shell
    VERSION 1.0
    QML_FILES
        Main.qml
        PanelWindow.qml
        DesktopWindow.qml
        Clock.qml
        TaskBar.qml
        TaskButton.qml
        SearchPill.qml
        NexusTray.qml
        CalendarPopup.qml
        SystemTray.qml
        TrayMenu.qml
        StatusButton.qml
        ControlCenter.qml
        NotificationButton.qml
        NotificationCard.qml
        NotificationCenter.qml
        NotificationPopups.qml
        WorkspaceSwitcher.qml
    IMPORTS Nexus.Core Nexus.Services Nexus.UI
    # Qt's own QML modules are loaded from the system at run time.
    NO_IMPORT_SCAN
)
target_link_libraries(nexus-shell PRIVATE
    Qt6::Quick Qt6::DBus Qt6::Widgets
    LayerShellQt::Interface
    nexuscore nexuscoreplugin nexusservices nexusservicesplugin nexusui nexusuiplugin
)
install(TARGETS nexus-shell ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
