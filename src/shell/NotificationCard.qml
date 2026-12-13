import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// One notification: app, time, summary, body, image, action buttons.
Rectangle {
    id: card
    property var n            // model row (notificationId, appName, appIcon, summary, body, image, actions, urgency, time)
    property bool showApp: true
    property bool popup: false
    signal closed()

    implicitHeight: col.implicitHeight + 2 * 10
    radius: Theme.radius
    color: hov.hovered && !popup ? Theme.hover : (popup ? Theme.surface : Theme.surface2)
    border.color: n.urgency === 2 ? Theme.danger : Theme.border
    HoverHandler { id: hov }
    MouseArea { anchors.fill: parent; onClicked: { Notifications.activate(card.n.notificationId); card.closed() } }

    function ago(t) {
        const s = (Date.now() - t.getTime()) / 1000
        if (s < 60) return "now"
        if (s < 3600) return Math.floor(s / 60) + " min"
        if (s < 86400) return t.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
        return t.toLocaleDateString(Qt.locale(), Locale.ShortFormat)
    }

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 10
        spacing: 4
        RowLayout {
            visible: card.showApp
            spacing: 6
            NxIcon { name: card.n.appIcon; size: 16 }
            NxText { text: card.n.appName; secondary: true; font.pixelSize: Theme.fontSize - 2; Layout.fillWidth: true }
            NxText { text: card.ago(card.n.time); secondary: true; font.pixelSize: Theme.fontSize - 2 }
            NxButton {
                icon: "window-close"
                iconSize: 12
                implicitWidth: 22
                implicitHeight: 22
                Accessible.name: "Dismiss"
                onClicked: card.popup ? Notifications.expirePopup(card.n.notificationId) : Notifications.dismiss(card.n.notificationId)
            }
        }
        RowLayout {
            spacing: 10
            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                NxText {
                    text: card.n.summary
                    strong: true
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                }
                NxText {
                    text: card.n.body
                    visible: text.length > 0
                    textFormat: Text.StyledText
                    secondary: true
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    maximumLineCount: card.popup ? 4 : 8
                    onLinkActivated: (l) => Launcher.openUrl(l)
                }
            }
            Image {
                visible: card.n.image.length > 0
                source: card.n.image
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                sourceSize: Qt.size(96, 96)
                fillMode: Image.PreserveAspectCrop
            }
        }
        Flow {
            visible: card.n.actions.length > 0
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: card.n.actions
                delegate: Rectangle {
                    required property var modelData
                    width: lbl.implicitWidth + 20
                    height: 28
                    radius: Theme.radius
                    color: am.containsMouse ? Theme.hover : Theme.surface
                    border.color: Theme.border
                    NxText { id: lbl; anchors.centerIn: parent; text: parent.modelData.label }
                    MouseArea { id: am; anchors.fill: parent; hoverEnabled: true; onClicked: { Notifications.invokeAction(card.n.notificationId, parent.modelData.key); card.closed() } }
                }
            }
        }
    }
}
