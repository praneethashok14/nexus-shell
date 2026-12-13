import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

// NEXUS quick actions in the panel: AI chat, clipboard history, and NEXUS Drop
// (drop files here to send them with LocalSend/AirDrop).
GridLayout {
    id: row
    property bool vertical: false
    property int buttonSize: 32
    flow: vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
    rowSpacing: 2
    columnSpacing: 2

    component Quick: NxButton {
        property string tip
        iconSize: 18
        Layout.preferredWidth: row.buttonSize
        Layout.preferredHeight: row.buttonSize
        NxToolTip { visible: parent.hovered; text: parent.tip }
        property bool hovered: false
        HoverHandler { onHoveredChanged: parent.hovered = hovered }
    }

    Quick { icon: "dialog-messages"; tip: "Ask AI (NEXUS)"; onClicked: Hub.openDashboard("chat") }
    Quick { icon: "edit-paste"; tip: "Clipboard history"; onClicked: Hub.openDashboard("clipboard") }
    Quick {
        id: drop
        icon: "document-send"
        tip: "NEXUS Drop: drop files here to send them"
        active: dropArea.containsDrag
        onClicked: Hub.openDashboard("drop")
        DropArea {
            id: dropArea
            anchors.fill: parent
            keys: ["text/uri-list"]
            onDropped: (d) => {
                if (!d.hasUrls) return
                const paths = []
                for (const u of d.urls) { const s = u.toString(); if (s.startsWith("file://")) paths.push(decodeURIComponent(s.substring(7))) }
                if (paths.length) Hub.drop(paths)
            }
        }
    }
}
