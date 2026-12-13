import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// Workspaces (KWin virtual desktops): one dot per workspace, the current one
// in the accent colour. Scroll to switch; the grid button opens KWin's Overview.
GridLayout {
    id: ws
    property bool vertical: false
    property int buttonSize: 32
    flow: vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
    rowSpacing: 2
    columnSpacing: 2

    NxButton {
        icon: "view-app-grid-symbolic"
        iconSize: 18
        Layout.preferredWidth: ws.buttonSize
        Layout.preferredHeight: ws.buttonSize
        Accessible.name: "Overview"
        onClicked: Workspaces.overview()
        onRightClicked: Workspaces.gridView()
        HoverHandler { id: ovHover }
        NxToolTip { visible: ovHover.hovered; text: "Overview (Meta+W)\nRight-click: all workspaces" }
    }

    Rectangle {
        visible: Workspaces.count > 1
        radius: Theme.radius
        color: Theme.surface2
        border.color: Theme.border
        Layout.preferredWidth: ws.vertical ? ws.buttonSize - 6 : dots.implicitWidth + 12
        Layout.preferredHeight: ws.vertical ? dots.implicitHeight + 12 : ws.buttonSize - 10
        Layout.alignment: Qt.AlignCenter
        WheelHandler { onWheel: (e) => (e.angleDelta.y > 0 || e.angleDelta.x > 0) ? Workspaces.previous() : Workspaces.next() }

        Grid {
            id: dots
            anchors.centerIn: parent
            flow: ws.vertical ? Grid.TopToBottom : Grid.LeftToRight
            columns: ws.vertical ? 1 : Workspaces.count
            spacing: 6
            Repeater {
                model: Workspaces
                delegate: Rectangle {
                    required property string workspaceId
                    required property string name
                    required property bool current
                    width: ws.vertical ? 10 : (current ? 22 : 10)
                    height: ws.vertical ? (current ? 22 : 10) : 10
                    radius: 5
                    color: current ? Theme.accent : (dm.containsMouse ? Theme.muted : Theme.border)
                    Behavior on width { NumberAnimation { duration: Theme.animation } }
                    Behavior on height { NumberAnimation { duration: Theme.animation } }
                    Accessible.role: Accessible.Button
                    Accessible.name: name
                    MouseArea {
                        id: dm
                        anchors.fill: parent
                        anchors.margins: -3
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onClicked: (m) => m.button === Qt.RightButton ? wsMenu.popup() : Workspaces.activate(parent.workspaceId)
                    }
                    NxToolTip { visible: dm.containsMouse; text: parent.name }
                }
            }
        }
    }

    NxMenu {
        id: wsMenu
        NxMenuItem { text: "Add workspace"; iconName: "list-add"; onTriggered: Workspaces.add() }
        NxMenuItem { text: "Remove current workspace"; iconName: "list-remove"; enabled: Workspaces.count > 1; onTriggered: Workspaces.remove(Workspaces.current) }
        NxMenuSeparator {}
        NxMenuItem { text: "Workspace settings…"; iconName: "configure"; onTriggered: Launcher.openNexusSettings("workspaces") }
    }
}
