import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

T.MenuItem {
    id: item
    property string iconName
    implicitHeight: Theme.row
    height: visible ? implicitHeight : 0
    implicitWidth: 240
    indicator: null
    leftPadding: Theme.pad
    rightPadding: Theme.pad
    contentItem: Row {
        spacing: 8
        NxIcon { name: item.checkable ? (item.checked ? "checkbox-checked-symbolic" : "") : item.iconName; size: 16
                 visible: item.checkable || item.iconName.length > 0; anchors.verticalCenter: parent.verticalCenter }
        NxText {
            text: item.text
            color: item.enabled ? Theme.text : Theme.muted
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    background: Rectangle {
        radius: Theme.radius - 2
        color: item.highlighted ? Theme.hover : "transparent"
    }
}
