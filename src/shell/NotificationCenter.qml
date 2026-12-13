import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// Notification centre: history grouped by app, Do Not Disturb, clear, rules.
NxPopup {
    id: center
    width: 380
    // Everything is in the centre now, so the corner popups go away.
    onOpened: { Notifications.markAllRead(); Notifications.expireAllPopups() }

    contentItem: ColumnLayout {
        implicitWidth: 356
        spacing: Theme.gap
        RowLayout {
            NxText { text: "Notifications"; strong: true; font.pixelSize: Theme.fontSize + 2; Layout.fillWidth: true }
            NxText { text: "Do Not Disturb"; secondary: true }
            NxSwitch { checked: Notifications.dnd; onToggled: Notifications.dnd = !Notifications.dnd }
        }
        NxText {
            visible: Notifications.dnd && Notifications.dndReason.length > 0 && Notifications.dndReason !== "Do Not Disturb is on"
            text: Notifications.dndReason
            secondary: true
        }
        NxText {
            visible: !Notifications.serving
            text: "Another notification service is running, so NEXUS can't show new notifications."
            color: Theme.warn
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 460)
            clip: true
            spacing: 6
            model: Notifications
            section.property: "group"
            section.criteria: ViewSection.FullString
            section.delegate: RowLayout {
                required property string section
                width: list.width
                height: 30
                NxText { text: Notifications.groupName(section); strong: true; Layout.fillWidth: true }
                NxButton { text: "Clear"; onClicked: Notifications.clearApp(section) }
            }
            delegate: NotificationCard {
                required property var model
                width: list.width
                n: model
                showApp: true
                onClosed: center.close()
            }
        }
        ColumnLayout {
            visible: list.count === 0
            Layout.fillWidth: true
            Layout.topMargin: 20
            Layout.bottomMargin: 20
            NxIcon { name: "notifications"; size: 32; opacity: 0.5; Layout.alignment: Qt.AlignHCenter }
            NxText { text: "No notifications"; secondary: true; Layout.alignment: Qt.AlignHCenter }
        }
        RowLayout {
            NxButton { icon: "configure"; text: "Settings"; iconSize: 16; onClicked: { center.close(); Launcher.openNexusSettings("notifications") } }
            Item { Layout.fillWidth: true }
            NxButton { text: "Clear all"; visible: list.count > 0; onClicked: Notifications.clearAll() }
        }
    }
}
