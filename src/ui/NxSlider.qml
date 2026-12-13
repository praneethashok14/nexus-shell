import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

// Slider in the NEXUS style. `moved(value)` fires while dragging.
T.Slider {
    id: s
    from: 0
    to: 100
    stepSize: 1
    implicitHeight: 24
    background: Rectangle {
        x: s.leftPadding
        y: s.topPadding + s.availableHeight / 2 - height / 2
        width: s.availableWidth
        height: 4
        radius: 2
        color: Theme.surface2
        border.color: Theme.border
        Rectangle {
            width: s.visualPosition * parent.width
            height: parent.height
            radius: 2
            color: Theme.accent
        }
    }
    handle: Rectangle {
        x: s.leftPadding + s.visualPosition * (s.availableWidth - width)
        y: s.topPadding + s.availableHeight / 2 - height / 2
        width: 16
        height: 16
        radius: 8
        color: Theme.surface
        border.color: s.pressed ? Theme.accent : Theme.border
        border.width: s.pressed ? 2 : 1
    }
}
