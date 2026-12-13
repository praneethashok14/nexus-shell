import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

Page {
    id: page
    title: "Notifications"
    subtitle: "Apps you've received notifications from are listed here."
    property bool dnd: Config.value("Notifications", "DoNotDisturb", false)
    property var apps: Config.list("Notifications", "KnownApps")
    Connections {
        target: Config
        function onChanged() {
            page.dnd = Config.value("Notifications", "DoNotDisturb", false)
            page.apps = Config.list("Notifications", "KnownApps")
        }
    }

    Section {
        SettingRow {
            icon: "notifications-disabled"
            label: "Do Not Disturb"
            description: "New notifications go to the notification centre without popping up. Critical ones still show."
            NxSwitch { checked: page.dnd; onToggled: Config.setValue("Notifications", "DoNotDisturb", !page.dnd) }
        }
    }

    Section {
        title: "Apps"
        NxText {
            visible: page.apps.length === 0
            Layout.margins: 8
            secondary: true
            text: "No apps yet."
        }
        Repeater {
            model: page.apps
            delegate: SettingRow {
                id: appRow
                required property string modelData
                icon: Apps.iconFor(modelData)
                label: Apps.nameFor(modelData)
                NxComboBox {
                    implicitWidth: 200
                    readonly property var rules: ["show", "quiet", "off"]
                    model: ["Show popups", "Only in the centre", "Off"]
                    currentIndex: Math.max(0, rules.indexOf(Config.value("Notifications", "App-" + appRow.modelData, "show")))
                    onActivated: (i) => i === 0 ? Config.reset("Notifications", "App-" + appRow.modelData)
                                                : Config.setValue("Notifications", "App-" + appRow.modelData, rules[i])
                }
            }
        }
    }
}
