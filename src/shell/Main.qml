import QtQuick
import QtQml
import Nexus.Services

// One desktop surface and one panel per screen; notification popups on the
// first screen. Screens added or removed at run time get their own surfaces.
QtObject {
    id: root
    property Instantiator desktops: Instantiator {
        model: Qt.application.screens
        delegate: DesktopWindow {}
    }
    property Instantiator panels: Instantiator {
        model: Qt.application.screens
        delegate: PanelWindow {}
    }
    property NotificationPopups popups: NotificationPopups {
        targetScreen: Qt.application.screens[0]
    }
    // org.nexus.Shell methods that open panel popups.
    property Connections shellBus: Connections {
        target: ShellBus
        function onToggleNotifications() { root.panels.objectAt(0)?.toggleNotifications() }
        function onToggleControlCenter() { root.panels.objectAt(0)?.toggleControlCenter() }
        function onToggleCalendar() { root.panels.objectAt(0)?.toggleCalendar() }
    }
}
