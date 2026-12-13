import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

T.Menu {
    id: menu
    // A real popup window: works from the panel and closes on outside clicks.
    popupType: T.Popup.Window
    padding: 4
    implicitWidth: 240
    delegate: NxMenuItem {}
    background: Rectangle {
        implicitWidth: 240
        color: Theme.surface
        border.color: Theme.border
        radius: Theme.radius
    }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animation } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animation } }
}
