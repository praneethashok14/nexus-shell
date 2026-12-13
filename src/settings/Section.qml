import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

// A card of related settings.
ColumnLayout {
    id: s
    property string title
    default property alias rows: inner.data
    Layout.fillWidth: true
    spacing: 6
    NxText { text: s.title; strong: true; visible: text.length > 0 }
    NxSurface {
        Layout.fillWidth: true
        implicitHeight: inner.implicitHeight + 2 * 6
        ColumnLayout {
            id: inner
            anchors.fill: parent
            anchors.margins: 6
            spacing: 0
        }
    }
}
