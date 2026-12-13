import QtQuick
import QtQuick.Layouts
import org.kde.layershell as LayerShell
import Nexus.Core
import Nexus.Services
import Nexus.UI

// New notifications, stacked in the corner next to the panel's end. The window
// is only as big as its cards, so it never blocks clicks elsewhere.
Window {
    id: popups
    required property var targetScreen
    readonly property string edge: Config.panelEdge
    readonly property int margin: 10
    screen: targetScreen
    color: "transparent"
    title: "NEXUS Notifications"
    width: 380
    height: Math.max(1, column.implicitHeight)
    visible: Notifications.popupCount > 0

    LayerShell.Window.scope: "nexus-notification"
    LayerShell.Window.layer: LayerShell.Window.LayerTop
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.anchors: (edge === "top" ? LayerShell.Window.AnchorTop : LayerShell.Window.AnchorBottom)
                               | (edge === "left" ? LayerShell.Window.AnchorLeft : LayerShell.Window.AnchorRight)
    LayerShell.Window.margins.top: margin
    LayerShell.Window.margins.bottom: margin
    LayerShell.Window.margins.left: margin
    LayerShell.Window.margins.right: margin

    Column {
        id: column
        width: parent.width
        spacing: 8
        Repeater {
            model: Notifications
            delegate: Item {
                id: slot
                required property var model
                required property int index
                readonly property bool shown: model.popup
                width: column.width
                height: shown ? card.implicitHeight : 0
                visible: shown

                NotificationCard {
                    id: card
                    width: parent.width
                    n: slot.model
                    popup: true
                    onClosed: Notifications.expirePopup(slot.model.notificationId)
                    layer.enabled: false
                }
                // Critical ones stay until dismissed; others go after their timeout
                // (default 6 s), paused while the pointer is over them.
                Timer {
                    running: slot.shown && slot.model.urgency !== 2 && slot.model.timeout !== 0 && !hover.hovered
                    interval: slot.model.timeout > 0 ? Math.max(slot.model.timeout, 3000) : 6000
                    onTriggered: Notifications.expirePopup(slot.model.notificationId)
                }
                HoverHandler { id: hover }
            }
        }
    }

}
