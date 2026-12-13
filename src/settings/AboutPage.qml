import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

Page {
    title: "About"
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8
        Image { source: "qrc:/qt/qml/Nexus/Core/nexus-logo.png"; sourceSize: Qt.size(128, 128); Layout.alignment: Qt.AlignHCenter }
        NxText { text: "NEXUS"; strong: true; font.pixelSize: Theme.fontSize + 10; Layout.alignment: Qt.AlignHCenter }
        NxText { text: "NEXUS Shell " + Session.version; secondary: true; Layout.alignment: Qt.AlignHCenter }
    }
    Section {
        title: "Session"
        SettingRow { label: "Session"; description: Session.environment("XDG_CURRENT_DESKTOP") === "NEXUS" ? "NEXUS (" + (Session.environment("NEXUS_SESSION_MODE") || "direct") + " mode)" : "Not running inside a NEXUS session" }
        SettingRow { label: "Window manager"; description: "KWin (Wayland)" }
        SettingRow { label: "NEXUS Hub"; description: Hub.installed ? "Installed" : "Not installed" }
    }
    Section {
        title: "Project"
        SettingRow {
            label: "Source code"
            description: "github.com/praneethashok14/nexus-shell"
            NxButton { text: "Open"; onClicked: Launcher.openUrl("https://github.com/praneethashok14/nexus-shell") }
        }
        SettingRow { label: "Licence"; description: "MIT, by Praneeth Ashok Kumar" }
    }
}
