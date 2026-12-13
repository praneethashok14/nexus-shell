import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as T
import Nexus.Core
import Nexus.UI

// NEXUS Settings: sidebar + page, the same layout as the NEXUS Dashboard.
Window {
    id: win
    property string startPage: ""
    property string page: pages.some(p => p.id === startPage) ? startPage : "nexus"
    readonly property var pages: [
        { id: "nexus", title: "NEXUS", icon: "qrc:/qt/qml/Nexus/Core/nexus-logo.png" },
        { id: "panel", title: "Panel", icon: "preferences-desktop" },
        { id: "desktop", title: "Desktop & wallpaper", icon: "preferences-desktop-wallpaper" },
        { id: "notifications", title: "Notifications", icon: "preferences-desktop-notification" },
        { id: "workspaces", title: "Workspaces", icon: "preferences-desktop-virtual" },
        { id: "system", title: "System", icon: "preferences-system" },
        { id: "about", title: "About", icon: "help-about" }
    ]
    function showPage(p: string) {
        if (p.length && pages.some(x => x.id === p)) page = p
        win.show(); win.raise(); win.requestActivate()
    }

    width: 940
    height: 640
    minimumWidth: 720
    minimumHeight: 480
    visible: true
    title: "NEXUS Settings"
    color: Theme.bg

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 230
            color: Theme.surface
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.pad
                spacing: 2
                RowLayout {
                    Layout.bottomMargin: Theme.gap
                    spacing: 8
                    Image { source: "qrc:/qt/qml/Nexus/Core/nexus-logo.png"; sourceSize: Qt.size(32, 32); Layout.preferredWidth: 32; Layout.preferredHeight: 32 }
                    NxText { text: "Settings"; strong: true; font.pixelSize: Theme.fontSize + 4 }
                }
                Repeater {
                    model: win.pages
                    delegate: NxButton {
                        id: navBtn
                        required property var modelData
                        Layout.fillWidth: true
                        active: win.page === modelData.id
                        onClicked: win.page = modelData.id
                        Accessible.name: modelData.title
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            spacing: 10
                            NxIcon { name: navBtn.modelData.icon; size: 18 }
                            NxText { text: navBtn.modelData.title; Layout.fillWidth: true }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        Loader {
            Layout.fillWidth: true
            Layout.fillHeight: true
            source: {
                switch (win.page) {
                case "panel": return "PanelPage.qml"
                case "desktop": return "DesktopPage.qml"
                case "notifications": return "NotificationsPage.qml"
                case "workspaces": return "WorkspacesPage.qml"
                case "system": return "SystemPage.qml"
                case "about": return "AboutPage.qml"
                default: return "NexusPage.qml"
                }
            }
        }
    }
}
