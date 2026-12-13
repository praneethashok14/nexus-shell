import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

T.ComboBox {
    id: c
    implicitHeight: Theme.row
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSize
    popup.popupType: T.Popup.Window
    contentItem: NxText { leftPadding: 10; text: c.displayText }
    background: Rectangle {
        radius: Theme.radius
        color: c.hovered ? Theme.hover : Theme.surface2
        border.color: c.activeFocus ? Theme.accent : Theme.border
    }
    indicator: NxIcon { name: "arrow-down"; size: 12; x: c.width - width - 10; y: (c.height - height) / 2 }
    delegate: T.ItemDelegate {
        required property var modelData
        required property int index
        width: ListView.view ? ListView.view.width : c.width
        highlighted: c.highlightedIndex === index
        contentItem: NxText { text: c.textRole ? modelData[c.textRole] : modelData }
        background: Rectangle { color: highlighted ? Theme.hover : "transparent"; radius: Theme.radius }
    }
    popup.background: Rectangle { color: Theme.surface; border.color: Theme.border; radius: Theme.radius }
}
