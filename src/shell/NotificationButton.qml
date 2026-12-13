import QtQuick
import Nexus.Core
import Nexus.Services
import Nexus.UI

// Bell in the panel: unread count, Do Not Disturb state; opens the
// notification centre.
NxButton {
    id: bell
    property string edge: "bottom"
    icon: Notifications.dnd ? "notifications-disabled" : "notifications"
    iconSize: 18
    active: center.visible
    Accessible.name: Notifications.unread > 0 ? Notifications.unread + " unread notifications" : "Notifications"
    function toggle() { center.visible ? center.close() : center.openAt(bell, edge) }
    onClicked: toggle()
    onRightClicked: Notifications.dnd = !Notifications.dnd

    Rectangle {
        visible: Notifications.unread > 0 && !Notifications.dnd
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 3
        width: Math.max(16, badge.implicitWidth + 8)
        height: 16
        radius: 8
        color: Theme.accent
        NxText {
            id: badge
            anchors.centerIn: parent
            text: Notifications.unread > 99 ? "99+" : Notifications.unread
            color: Theme.accentFg
            font.pixelSize: 10
            strong: true
        }
    }
    HoverHandler { id: hov }
    NxToolTip { visible: hov.hovered && !center.visible; text: Notifications.dnd ? "Notifications (Do Not Disturb)\nRight-click to turn it off" : "Notifications\nRight-click for Do Not Disturb" }

    NotificationCenter { id: center }
}
