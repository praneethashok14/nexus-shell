import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

// Tooltip that is a real popup window, so it can leave the panel's surface.
T.ToolTip {
    id: tip
    popupType: T.Popup.Window
    delay: 600
    padding: 6
    leftPadding: 10
    rightPadding: 10
    contentItem: NxText { text: tip.text; elide: Text.ElideNone }
    background: Rectangle { color: Theme.surface; border.color: Theme.border; radius: Theme.radius }
}
