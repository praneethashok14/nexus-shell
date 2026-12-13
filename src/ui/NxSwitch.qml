import QtQuick
import Nexus.Core

// On/off switch in the NEXUS style (accent track when on).
Item {
    id: sw
    property bool checked: false
    property bool enabled: true
    signal toggled()
    implicitWidth: 36
    implicitHeight: 20
    opacity: enabled ? 1 : 0.5
    activeFocusOnTab: true
    Accessible.role: Accessible.CheckBox
    Accessible.checked: checked
    Keys.onSpacePressed: if (enabled) sw.toggled()

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: sw.checked ? Theme.accent : Theme.surface2
        border.color: sw.checked ? Theme.accent : Theme.border
        Behavior on color { ColorAnimation { duration: Theme.animation } }
        Rectangle {
            width: parent.height - 6
            height: width
            radius: width / 2
            y: 3
            x: sw.checked ? parent.width - width - 3 : 3
            color: sw.checked ? Theme.accentFg : Theme.muted
            Behavior on x { NumberAnimation { duration: Theme.animation } }
        }
    }
    MouseArea {
        anchors.fill: parent
        enabled: sw.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: sw.toggled()
    }
}
