import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

T.TextField {
    id: f
    color: Theme.text
    placeholderTextColor: Theme.muted
    selectionColor: Theme.accent
    selectedTextColor: Theme.accentFg
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSize
    leftPadding: 10
    rightPadding: 10
    implicitHeight: Theme.row
    background: Rectangle {
        radius: Theme.radius
        color: Theme.surface2
        border.color: f.activeFocus ? Theme.accent : Theme.border
    }
}
