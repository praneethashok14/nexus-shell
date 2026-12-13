import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

Page {
    title: "NEXUS"
    subtitle: "The NEXUS desktop is built around NEXUS Hub: Search, AI, Clipboard, Drop and Automation are the same everywhere. Their settings live in the NEXUS Dashboard, so there is one place for each thing."

    Section {
        title: "NEXUS Hub"
        SettingRow {
            icon: "qrc:/qt/qml/Nexus/Core/nexus-logo.png"
            label: Hub.installed ? "NEXUS Hub is installed" : "NEXUS Hub is not installed"
            description: Hub.installed ? "Runs in the background in every NEXUS session." : "Install the nexus-hub package to get Search, AI and the rest."
            NxButton { text: "Open Dashboard"; enabled: Hub.installed; onClicked: Hub.openDashboard("") }
        }
        SettingRow {
            icon: "search"
            label: "Nexus Search"
            description: "Press the Meta key, or click the NEXUS button in the panel."
            NxButton { text: "Try it"; enabled: Hub.installed; onClicked: Hub.openSearch() }
        }
    }

    Section {
        title: "Appearance"
        SettingRow {
            icon: "preferences-desktop-theme"
            label: "Theme: " + (Theme.mode === "dark" ? "Dark" : Theme.mode === "light" ? "Light" : "Follow system")
            description: "Light and dark mode, accent colour and density are shared by NEXUS Hub and the whole desktop."
            Row {
                spacing: 8
                Rectangle { width: 22; height: 22; radius: 11; color: Theme.accent; border.color: Theme.border; anchors.verticalCenter: parent.verticalCenter }
                NxButton { text: "Change…"; enabled: Hub.installed; onClicked: Hub.openDashboard("settings") }
            }
        }
        SettingRow {
            icon: "preferences-desktop-font"
            label: "Density: " + (Theme.density === "compact" ? "Compact" : "Comfortable")
        }
    }

    Section {
        title: "NEXUS features"
        GridLayout {
            Layout.fillWidth: true
            Layout.margins: 8
            columns: 3
            columnSpacing: 8
            rowSpacing: 8
            Repeater {
                model: [
                    { s: "chat", t: "AI chat & providers", i: "dialog-messages" },
                    { s: "palette", t: "Command palette", i: "run-build" },
                    { s: "clipboard", t: "Clipboard history", i: "edit-paste" },
                    { s: "drop", t: "NEXUS Drop", i: "document-send" },
                    { s: "automation", t: "Automation", i: "media-playlist-repeat" },
                    { s: "extensions", t: "Extensions", i: "plugins" },
                    { s: "monitor", t: "System monitor", i: "utilities-system-monitor" },
                    { s: "actions", t: "Quick actions", i: "system-run" },
                    { s: "settings", t: "Hub settings", i: "configure" }
                ]
                delegate: NxButton {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 40
                    icon: modelData.i
                    text: modelData.t
                    iconSize: 18
                    enabled: Hub.installed
                    onClicked: Hub.openDashboard(modelData.s)
                }
            }
        }
    }
}
