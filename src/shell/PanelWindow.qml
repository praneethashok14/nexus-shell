import QtQuick
import QtQuick.Layouts
import org.kde.layershell as LayerShell
import Nexus.Core
import Nexus.UI

// NEXUS Panel: NEXUS launcher and Search, workspaces, the taskbar (pinned and
// open apps), NEXUS quick actions, app tray, status/control centre,
// notifications and the clock.
Window {
    id: panel
    required property var modelData        // the QScreen this surface belongs to
    readonly property var targetScreen: modelData
    readonly property string edge: Config.panelEdge
    readonly property bool vertical: edge === "left" || edge === "right"
    readonly property int size: Config.panelSize
    readonly property bool primary: index === 0
    required property int index
    function toggleNotifications() { bell.toggle() }
    function toggleControlCenter() { status.toggle() }
    function toggleCalendar() { clock.toggleCalendar() }

    screen: targetScreen
    visible: true
    color: Theme.surface
    title: "NEXUS Panel"
    width: vertical ? size : targetScreen.width
    height: vertical ? targetScreen.height : size

    Component.onCompleted: console.info("nexus-shell: panel on", targetScreen.name, targetScreen.width + "x" + targetScreen.height, "@" + targetScreen.devicePixelRatio)

    LayerShell.Window.scope: "nexus-panel"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand
    LayerShell.Window.exclusionZone: size
    LayerShell.Window.anchors: {
        switch (edge) {
        case "top": return LayerShell.Window.AnchorTop | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
        case "left": return LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        case "right": return LayerShell.Window.AnchorRight | LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
        default: return LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
        }
    }

    // 1px border on the side facing the desktop.
    Rectangle {
        color: Theme.border
        width: panel.vertical ? 1 : parent.width
        height: panel.vertical ? parent.height : 1
        x: panel.edge === "left" ? parent.width - 1 : 0
        y: panel.edge === "top" ? parent.height - 1 : 0
    }

    GridLayout {
        anchors.fill: parent
        anchors.margins: 4
        flow: panel.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
        rows: panel.vertical ? -1 : 1
        columns: panel.vertical ? 1 : -1
        rowSpacing: 4
        columnSpacing: 4

        NxButton {
            id: launcher
            icon: "qrc:/qt/qml/Nexus/Core/nexus-logo.png"
            iconSize: Math.round(panel.size * 0.62)
            tooltip: Hub.installed ? "Nexus Search" : "NEXUS Hub is not installed"
            Layout.preferredWidth: panel.size - 8
            Layout.preferredHeight: panel.size - 8
            onClicked: Hub.openSearch()
            onRightClicked: Hub.openDashboard("")
        }

        SearchPill {
            visible: Config.panelSearch
            compact: panel.vertical || panel.width < 1100
            Layout.preferredHeight: Math.min(Theme.row, panel.size - 10)
            Layout.preferredWidth: implicitWidth
            Layout.alignment: Qt.AlignCenter
        }

        Rectangle {
            Layout.preferredWidth: panel.vertical ? panel.size - 16 : 1
            Layout.preferredHeight: panel.vertical ? 1 : panel.size - 16
            Layout.alignment: Qt.AlignCenter
            color: Theme.border
        }

        WorkspaceSwitcher {
            visible: Config.panelWorkspaces
            vertical: panel.vertical
            buttonSize: Math.min(36, panel.size - 8)
            Layout.alignment: Qt.AlignCenter
        }

        TaskBar {
            vertical: panel.vertical
            buttonSize: panel.size - 6
            Layout.fillWidth: !panel.vertical
            Layout.fillHeight: panel.vertical
            Layout.alignment: panel.vertical ? Qt.AlignHCenter | Qt.AlignTop : Qt.AlignLeft | Qt.AlignVCenter
            Layout.preferredWidth: panel.vertical ? panel.size : -1
            Layout.preferredHeight: panel.vertical ? -1 : panel.size - 6
        }

        NexusTray {
            vertical: panel.vertical
            buttonSize: Math.min(32, panel.size - 10)
            Layout.alignment: Qt.AlignCenter
        }

        SystemTray {
            vertical: panel.vertical
            edge: panel.edge
            buttonSize: Math.min(32, panel.size - 10)
            Layout.alignment: Qt.AlignCenter
        }

        StatusButton {
            id: status
            vertical: panel.vertical
            edge: panel.edge
            buttonSize: Math.min(36, panel.size - 8)
            Layout.alignment: Qt.AlignCenter
        }

        NotificationButton {
            id: bell
            edge: panel.edge
            Layout.preferredWidth: Math.min(36, panel.size - 8)
            Layout.preferredHeight: Math.min(36, panel.size - 8)
            Layout.alignment: Qt.AlignCenter
        }

        Clock {
            id: clock
            vertical: panel.vertical
            edge: panel.edge
            Layout.alignment: Qt.AlignCenter
        }
    }
}
