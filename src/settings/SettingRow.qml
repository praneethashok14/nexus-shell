import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

// label + description on the left, a control on the right.
RowLayout {
    id: r
    property string label
    property string description
    property string icon
    default property alias control: slot.data
    Layout.fillWidth: true
    Layout.minimumHeight: 48
    Layout.leftMargin: 8
    Layout.rightMargin: 8
    spacing: 12
    NxIcon { name: r.icon; size: 22; visible: r.icon.length > 0 }
    ColumnLayout {
        spacing: 0
        Layout.fillWidth: true
        NxText { text: r.label; Layout.fillWidth: true }
        NxText { text: r.description; secondary: true; visible: text.length > 0; font.pixelSize: Theme.fontSize - 2; wrapMode: Text.Wrap; Layout.fillWidth: true }
    }
    Item { id: slot; implicitWidth: childrenRect.width; implicitHeight: childrenRect.height }
}
