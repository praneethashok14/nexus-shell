import QtQuick
import QtQml

// One desktop surface and one panel per screen. Screens added or removed at run
// time get their own surfaces automatically.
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
}
