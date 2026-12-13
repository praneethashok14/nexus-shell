import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as T
import Nexus.Core
import Nexus.UI

// A scrolling settings page with a title.
T.ScrollView {
    id: page
    property string title
    property string subtitle
    default property alias content: col.data
    contentWidth: availableWidth
    clip: true
    ColumnLayout {
        id: col
        width: Math.min(page.availableWidth - 2 * 24, 720)
        x: 24
        spacing: Theme.gap + 4
        Item { Layout.preferredHeight: 12 }
        NxText { text: page.title; strong: true; font.pixelSize: Theme.fontSize + 8 }
        NxText { text: page.subtitle; secondary: true; visible: text.length > 0; wrapMode: Text.Wrap; Layout.fillWidth: true }
    }
}
