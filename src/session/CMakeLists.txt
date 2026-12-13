# startnexus: the NEXUS session entry point (what the display manager runs) and
# its session supervisor.
qt6_add_executable(startnexus
    main.cpp
    environment.cpp environment.h
    supervisor.cpp supervisor.h
    sessionservice.cpp sessionservice.h
    systemd.cpp systemd.h
    signals.cpp signals.h
)
target_link_libraries(startnexus PRIVATE Qt6::Core Qt6::DBus)
install(TARGETS startnexus ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
