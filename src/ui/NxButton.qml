import QtQuick
import Nexus.Core

// A flat NEXUS button: icon and/or label, hover background, accent when active.
// Same feel as the Hub's sidebar/toolbar buttons: no gradients, no glass.
Item {
    id: root
    property string icon
    property string text
    property bool active: false
    property int iconSize: 22
    property string tooltip
    signal clicked()
    signal rightClicked()

    implicitWidth: Math.max(height, row.implicitWidth + 2 * Theme.pad)
    implicitHeight: Theme.row
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text.length ? text : tooltip
    Accessible.onPressAction: root.clicked()
    Keys.onReturnPressed: root.clicked()
    Keys.onSpacePressed: root.clicked()

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: root.active ? Qt.alpha(Theme.accent, 0.18)
             : mouse.pressed ? Theme.hover
             : (mouse.containsMouse || root.activeFocus) ? Theme.hover : "transparent"
        border.width: root.activeFocus ? 1 : 0
        border.color: Theme.accent
        Behavior on color { ColorAnimation { duration: Theme.animation } }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 6
        NxIcon { name: root.icon; size: root.iconSize; visible: root.icon.length > 0; anchors.verticalCenter: parent.verticalCenter }
        NxText { text: root.text; visible: root.text.length > 0; anchors.verticalCenter: parent.verticalCenter }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: (m) => m.button === Qt.RightButton ? root.rightClicked() : root.clicked()
    }
}
