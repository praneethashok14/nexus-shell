import QtQuick
import QtQuick.Layouts
import Nexus.Core

// A control-centre tile: icon, title and state line. Clicking toggles; the
// chevron (if `expandable`) opens details.
Rectangle {
    id: tile
    property string icon
    property string title
    property string subtitle
    property bool checked: false
    property bool expandable: false
    signal toggled()
    signal expand()

    implicitHeight: 52
    radius: Theme.radius
    color: checked ? Qt.alpha(Theme.accent, 0.16) : (hover.hovered ? Theme.hover : Theme.surface2)
    border.color: checked ? Qt.alpha(Theme.accent, 0.5) : Theme.border
    Behavior on color { ColorAnimation { duration: Theme.animation } }
    Accessible.role: Accessible.CheckBox
    Accessible.name: title
    Accessible.checked: checked

    HoverHandler { id: hover }
    MouseArea { anchors.fill: parent; onClicked: tile.toggled() }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 4
        spacing: 8
        Rectangle {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            radius: 15
            color: tile.checked ? Theme.accent : Theme.surface
            border.color: tile.checked ? Theme.accent : Theme.border
            NxIcon { anchors.centerIn: parent; name: tile.icon; size: 16 }
        }
        ColumnLayout {
            spacing: 0
            Layout.fillWidth: true
            NxText { text: tile.title; strong: true; Layout.fillWidth: true }
            NxText { text: tile.subtitle; secondary: true; font.pixelSize: Theme.fontSize - 2; visible: text.length > 0; Layout.fillWidth: true }
        }
        NxButton {
            visible: tile.expandable
            icon: "go-next"
            iconSize: 16
            Layout.preferredWidth: 28
            Layout.preferredHeight: 40
            onClicked: tile.expand()
        }
    }
}
