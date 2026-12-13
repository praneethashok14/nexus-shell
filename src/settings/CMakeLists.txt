# NEXUS Settings: one settings app for the NEXUS desktop. Shell settings live in
# ~/.config/nexus/shellrc (the shell picks changes up live); NEXUS Hub settings
# (theme, AI providers...) open in the Hub; hardware pages reuse KDE's modules.
qt6_add_executable(nexus-settings main.cpp)
qt6_add_qml_module(nexus-settings
    URI Nexus.Settings
    VERSION 1.0
    QML_FILES
        Main.qml
        Page.qml
        Section.qml
        SettingRow.qml
        NexusPage.qml
        PanelPage.qml
        DesktopPage.qml
        NotificationsPage.qml
        WorkspacesPage.qml
        SystemPage.qml
        AboutPage.qml
    IMPORTS Nexus.Core Nexus.Services Nexus.UI
    NO_IMPORT_SCAN
)
target_link_libraries(nexus-settings PRIVATE
    Qt6::Quick Qt6::DBus Qt6::Widgets
    nexuscore nexuscoreplugin nexusservices nexusservicesplugin nexusui nexusuiplugin
)
install(TARGETS nexus-settings ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
