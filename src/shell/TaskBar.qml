import QtQuick
import Nexus.Core
import Nexus.Services

// Pinned apps and open windows, grouped by app.
Item {
    id: bar
    property bool vertical: false
    property int buttonSize: 40
    implicitWidth: vertical ? buttonSize : list.contentWidth
    implicitHeight: vertical ? list.contentHeight : buttonSize

    TasksModel {
        id: taskModel
        onAvailableChanged: console.info("nexus-shell: window management", taskModel.available ? "connected" : "not available")
    }
    Component.onCompleted: console.info("nexus-shell: taskbar", taskModel.rowCount(), "entries", width, height)

    ListView {
        id: list
        anchors.fill: parent
        orientation: bar.vertical ? ListView.Vertical : ListView.Horizontal
        interactive: false
        spacing: 2
        model: taskModel
        delegate: TaskButton {
            tasks: taskModel
            vertical: bar.vertical
            size: bar.buttonSize
        }
        add: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animation } }
        displaced: Transition { NumberAnimation { properties: "x,y"; duration: Theme.animation } }
    }
}
