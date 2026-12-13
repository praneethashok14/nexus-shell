import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

Page {
    id: page
    title: "Panel"
    subtitle: "Changes apply right away."
    property var pinned: Config.list("Panel", "Pinned")
    Connections { target: Config; function onChanged() { page.pinned = Config.list("Panel", "Pinned") } }

    Section {
        title: "Layout"
        SettingRow {
            label: "Position"
            NxComboBox {
                implicitWidth: 160
                model: ["Bottom", "Top", "Left", "Right"]
                currentIndex: ["bottom", "top", "left", "right"].indexOf(Config.panelEdge)
                onActivated: (i) => Config.setValue("Panel", "Edge", ["bottom", "top", "left", "right"][i])
            }
        }
        SettingRow {
            label: "Size"
            description: Config.panelSize + " px"
            NxSlider { implicitWidth: 220; from: 32; to: 96; stepSize: 2; value: Config.panelSize; onMoved: Config.setValue("Panel", "Size", Math.round(value)) }
        }
    }

    Section {
        title: "Items"
        SettingRow {
            label: "Search field"
            description: "\"Search or ask NEXUS\" next to the NEXUS button."
            NxSwitch { checked: Config.panelSearch; onToggled: Config.setValue("Panel", "ShowSearch", !Config.panelSearch) }
        }
        SettingRow {
            label: "Workspaces"
            description: "Overview button and workspace switcher."
            NxSwitch { checked: Config.panelWorkspaces; onToggled: Config.setValue("Panel", "ShowWorkspaces", !Config.panelWorkspaces) }
        }
        SettingRow {
            label: "Show seconds on the clock"
            NxSwitch { checked: Config.showSeconds; onToggled: Config.setValue("Clock", "ShowSeconds", !Config.showSeconds) }
        }
    }

    Section {
        title: "Pinned apps"
        NxText {
            Layout.margins: 8
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            secondary: true
            text: page.pinned.length ? "Pin apps from the taskbar: right-click an app and choose Pin to Taskbar." : "Using the default pins (NEXUS, Files, browser, Terminal, Kate). Right-click an app in the taskbar to pin or unpin it."
        }
        Repeater {
            model: page.pinned
            delegate: SettingRow {
                required property string modelData
                required property int index
                icon: Apps.iconFor(modelData)
                label: Apps.nameFor(modelData)
                description: modelData
                Row {
                    spacing: 4
                    NxButton { icon: "go-up"; iconSize: 16; implicitWidth: 30; enabled: index > 0; onClicked: page.move(index, -1) }
                    NxButton { icon: "go-down"; iconSize: 16; implicitWidth: 30; enabled: index < page.pinned.length - 1; onClicked: page.move(index, 1) }
                    NxButton { icon: "list-remove"; iconSize: 16; implicitWidth: 30; onClicked: page.removeAt(index) }
                }
            }
        }
        SettingRow {
            visible: page.pinned.length > 0
            label: "Reset to the default pins"
            NxButton { text: "Reset"; onClicked: Config.reset("Panel", "Pinned") }
        }
    }

    function move(i, d) {
        const l = pinned.slice(); const t = l[i]; l[i] = l[i + d]; l[i + d] = t
        Config.setList("Panel", "Pinned", l)
    }
    function removeAt(i) {
        const l = pinned.slice(); l.splice(i, 1)
        Config.setList("Panel", "Pinned", l)
    }
}
