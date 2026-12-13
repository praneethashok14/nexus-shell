# NEXUS Core: shared services for every NEXUS process (shell, settings, future
# components). Exposed to C++ as libnexuscore and to QML as the module Nexus.Core.
qt6_add_library(nexuscore STATIC)
set_target_properties(nexuscore PROPERTIES POSITION_INDEPENDENT_CODE ON)

set_source_files_properties(../../data/logo/nexus-logo.png PROPERTIES QT_RESOURCE_ALIAS nexus-logo.png)
qt6_add_qml_module(nexuscore
    URI Nexus.Core
    VERSION 1.0
    SOURCES
        config.cpp config.h
        hubsettings.cpp hubsettings.h
        theme.cpp theme.h
        hub.cpp hub.h
        launcher.cpp launcher.h
        session.cpp session.h
        iconprovider.cpp iconprovider.h
    RESOURCES
        ../../data/logo/nexus-logo.png
)

target_include_directories(nexuscore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nexuscore PUBLIC
    Qt6::Core Qt6::Gui Qt6::DBus Qt6::Qml Qt6::Quick Qt6::Sql
    KF6::ConfigCore KF6::CoreAddons
)
