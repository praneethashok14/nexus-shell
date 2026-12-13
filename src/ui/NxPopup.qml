import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

// A NEXUS popup: a real popup window (works from layer-shell panels and closes on
// outside clicks), solid surface, 1px border, no blur.
T.Popup {
    id: popup
    popupType: T.Popup.Window
    padding: Theme.pad
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
    background: Rectangle {
        color: Theme.surface
        border.color: Theme.border
        radius: Theme.radius
    }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animation } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animation } }

    // Place the popup next to `anchorItem`, on the side away from the panel edge.
    property Item anchorItem: parent
    property string edge: "bottom"
    function openAt(item, panelEdge) {
        anchorItem = item
        edge = panelEdge
        parent = item
        const w = implicitWidth, h = implicitHeight
        switch (panelEdge) {
        case "top": x = Math.round((item.width - w) / 2); y = item.height + 6; break
        case "left": x = item.width + 6; y = Math.round((item.height - h) / 2); break
        case "right": x = -w - 6; y = Math.round((item.height - h) / 2); break
        default: x = Math.round((item.width - w) / 2); y = -h - 6
        }
        open()
    }
}
