# NEXUS Services: models of the running system for the shell's QML (windows and
# tasks, apps, later tray, notifications, audio, network, power, workspaces).
qt6_add_library(nexusservices STATIC)
set_target_properties(nexusservices PROPERTIES POSITION_INDEPENDENT_CODE ON)

include(ECMQtDeclareLoggingCategory OPTIONAL)
if(Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
    set(private_code_option PRIVATE_CODE)
endif()
qt6_generate_wayland_protocol_client_sources(nexusservices
    ${private_code_option}
    FILES ${PLASMA_WAYLAND_PROTOCOLS_DIR}/plasma-window-management.xml
)

qt6_add_qml_module(nexusservices
    URI Nexus.Services
    VERSION 1.0
    SOURCES
        windows.cpp windows.h
        apps.cpp apps.h
        tasksmodel.cpp tasksmodel.h
        windowiconprovider.cpp windowiconprovider.h
        tray.cpp tray.h
        notifications.cpp notifications.h
        audio.cpp audio.h
        network.cpp network.h
        bluetooth.cpp bluetooth.h
        power.cpp power.h
        workspaces.cpp workspaces.h
        files.cpp files.h
)
target_include_directories(nexusservices PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(nexusservices PUBLIC
    Qt6::Quick Qt6::DBus Qt6::WaylandClient Qt6::Concurrent
    KF6::ConfigCore KF6::Service KF6::KIOGui KF6::KIOWidgets
    KF6::PulseAudioQt KF6::NetworkManagerQt KF6::BluezQt KF6::Solid
    Wayland::Client
    nexuscore
)
