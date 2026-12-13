import QtQuick
import QtQuick.Layouts
import org.kde.layershell as LayerShell
import Nexus.Core
import Nexus.UI

// NEXUS Panel. Stage 1: launcher button and clock. Running apps, tray and
// status indicators come in stage 4.
Window {
    id: panel
    required property var modelData        // the QScreen this surface belongs to
    readonly property var targetScreen: modelData
    readonly property string edge: Config.panelEdge
    readonly property bool vertical: edge === "left" || edge === "right"
    readonly property int size: Config.panelSize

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
            icon: "nexus"
            iconSize: Math.round(panel.size * 0.6)
            tooltip: Hub.installed ? "Nexus Search" : "NEXUS Hub is not installed"
            Layout.preferredWidth: panel.size - 8
            Layout.preferredHeight: panel.size - 8
            onClicked: Hub.openSearch()
            onRightClicked: Hub.openDashboard("")
        }

        Item { Layout.fillWidth: !panel.vertical; Layout.fillHeight: panel.vertical }

        Clock {
            vertical: panel.vertical
            Layout.alignment: Qt.AlignCenter
        }
    }
}
