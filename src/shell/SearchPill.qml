import QtQuick
import Nexus.Core
import Nexus.UI

// "Search or ask NEXUS": the panel's entry to Nexus Search (apps, files,
// commands, AI). Opens the one Nexus Search of NEXUS Hub.
Item {
    id: pill
    property bool compact: false
    implicitWidth: compact ? height : 220
    implicitHeight: Theme.row
    Accessible.role: Accessible.Button
    Accessible.name: "Search or ask NEXUS"

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: mouse.containsMouse ? Theme.hover : Theme.surface2
        border.color: Theme.border
        Behavior on color { ColorAnimation { duration: Theme.animation } }
    }
    Row {
        anchors.verticalCenter: parent.verticalCenter
        x: pill.compact ? (pill.width - 16) / 2 : 12
        spacing: 8
        NxIcon { name: "search"; size: 16; anchors.verticalCenter: parent.verticalCenter }
        NxText {
            visible: !pill.compact
            text: Hub.installed ? "Search or ask NEXUS" : "NEXUS Hub not installed"
            secondary: true
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        onClicked: Hub.openSearch()
    }
    NxToolTip { visible: mouse.containsMouse; text: "Nexus Search (Meta)" }
}
