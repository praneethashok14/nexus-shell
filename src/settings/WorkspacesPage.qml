import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

Page {
    title: "Workspaces"
    subtitle: "Workspaces are KWin's virtual desktops. Meta+W shows the Overview; Meta+G shows all workspaces."

    Section {
        title: Workspaces.count + (Workspaces.count === 1 ? " workspace" : " workspaces")
        Repeater {
            model: Workspaces
            delegate: SettingRow {
                id: wsRow
                required property string workspaceId
                required property string name
                required property int number
                required property bool current
                label: number + "."
                description: current ? "Current" : ""
                Row {
                    spacing: 6
                    NxTextField {
                        width: 220
                        text: wsRow.name
                        onEditingFinished: if (text.trim().length) Workspaces.rename(wsRow.workspaceId, text.trim())
                    }
                    NxButton { text: "Switch"; visible: !wsRow.current; onClicked: Workspaces.activate(wsRow.workspaceId) }
                    NxButton { icon: "list-remove"; iconSize: 16; implicitWidth: 30; enabled: Workspaces.count > 1; onClicked: Workspaces.remove(wsRow.workspaceId) }
                }
            }
        }
        SettingRow {
            label: "Add a workspace"
            NxButton { icon: "list-add"; text: "Add"; iconSize: 16; onClicked: Workspaces.add() }
        }
    }

    Section {
        title: "More"
        SettingRow {
            label: "Shortcuts and switching animation"
            NxButton { text: "Open"; onClicked: Launcher.openSystemSettings("kcm_kwin_virtualdesktops") }
        }
    }
}
