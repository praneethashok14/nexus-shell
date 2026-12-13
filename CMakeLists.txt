cmake_minimum_required(VERSION 3.22)
project(nexus-shell VERSION 0.2.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

set(QT_MIN_VERSION 6.6)
set(KF_MIN_VERSION 6.0)

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(ECMQmlModule)
include(FeatureSummary)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Widgets DBus Qml Quick QuickControls2 Sql Concurrent WaylandClient)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS Config CoreAddons Service KIO Solid BluezQt NetworkManagerQt)
find_package(KF6PulseAudioQt 1.4 REQUIRED)
find_package(PlasmaWaylandProtocols 1.10 REQUIRED)
find_package(Wayland REQUIRED COMPONENTS Client)
find_package(LayerShellQt REQUIRED)

option(NEXUS_SYSTEMD "Install systemd user units" ON)

# Where NEXUS keeps its session-only defaults. Prepended to XDG_CONFIG_DIRS inside
# a NEXUS session only, so Plasma sessions never see these files.
set(NEXUS_XDG_DIR "${KDE_INSTALL_FULL_DATADIR}/nexus/xdg")
set(NEXUS_LIBEXEC_DIR "${KDE_INSTALL_FULL_LIBEXECDIR}")

configure_file(src/config-nexus.h.in ${CMAKE_CURRENT_BINARY_DIR}/config-nexus.h)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

add_subdirectory(src/core)
add_subdirectory(src/services)
add_subdirectory(src/ui)
add_subdirectory(src/shell)
add_subdirectory(src/session)
add_subdirectory(src/settings)
add_subdirectory(data)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
