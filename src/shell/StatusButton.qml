import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// Network, volume, Bluetooth and battery at a glance. Click: NEXUS Control Centre.
// Scroll: volume.
Item {
    id: status
    property bool vertical: false
    property int buttonSize: 32
    property string edge: "bottom"
    implicitWidth: vertical ? buttonSize : row.implicitWidth + 12
    implicitHeight: vertical ? row.implicitHeight + 12 : buttonSize
    Accessible.role: Accessible.Button
    Accessible.name: "Control Centre"
    function toggle() { cc.visible ? cc.close() : cc.openAt(status, edge) }

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: cc.visible ? Qt.alpha(Theme.accent, 0.18) : mouse.containsMouse ? Theme.hover : "transparent"
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: (m) => m.button === Qt.MiddleButton ? (Audio.muted = !Audio.muted) : status.toggle()
        onWheel: (w) => Audio.step(w.angleDelta.y > 0 ? 5 : -5)
    }
    GridLayout {
        id: row
        anchors.centerIn: parent
        flow: status.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
        columnSpacing: 6
        rowSpacing: 6
        NxIcon { name: Network.iconName; size: 16 }
        NxIcon { name: Audio.iconName; size: 16; visible: Audio.available }
        NxIcon { name: "preferences-system-bluetooth-activated"; size: 16; visible: Bluetooth.connectedCount > 0 }
        NxIcon { name: Power.batteryIcon; size: 16; visible: Power.hasBattery }
        NxText {
            visible: Power.hasBattery && !status.vertical
            text: Power.percent + "%"
            font.pixelSize: Theme.fontSize - 2
            color: Power.percent <= 10 && !Power.pluggedIn ? Theme.danger : Theme.text
        }
    }
    HoverHandler { id: hov }
    NxToolTip {
        visible: hov.hovered && !cc.visible
        text: (Network.connected ? Network.connectionName : "Not connected")
              + (Audio.available ? "\nVolume " + (Audio.muted ? "muted" : Audio.volume + "%") : "")
              + (Power.hasBattery ? "\nBattery " + Power.percent + "%" + (Power.charging ? ", charging" : "") : "")
    }

    ControlCenter { id: cc }
}
