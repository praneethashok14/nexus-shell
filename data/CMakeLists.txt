# Session entry, systemd units, KWin permissions and NEXUS-only defaults.
configure_file(nexus.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/nexus.desktop @ONLY)
configure_file(nexus-fallback.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/nexus-fallback.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/nexus.desktop ${CMAKE_CURRENT_BINARY_DIR}/nexus-fallback.desktop
        DESTINATION ${KDE_INSTALL_DATADIR}/wayland-sessions)

configure_file(io.github.praneethashok14.nexus.shell.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/io.github.praneethashok14.nexus.shell.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.praneethashok14.nexus.shell.desktop DESTINATION ${KDE_INSTALL_APPDIR})

if(NEXUS_SYSTEMD)
    foreach(unit nexus-session.target nexus-kwin.service nexus-shell.service nexus-hub.service)
        configure_file(systemd/${unit}.in ${CMAKE_CURRENT_BINARY_DIR}/${unit} @ONLY)
        install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${unit} DESTINATION ${KDE_INSTALL_SYSTEMDUSERUNITDIR})
    endforeach()
endif()

# Only read inside a NEXUS session (startnexus prepends this dir to XDG_CONFIG_DIRS).
install(FILES xdg/kwinrc DESTINATION ${KDE_INSTALL_DATADIR}/nexus/xdg)
install(FILES nexus-portals.conf DESTINATION ${KDE_INSTALL_DATADIR}/xdg-desktop-portal)
