import QtQuick
import Nexus.Core
import Nexus.Services
import Nexus.UI

// One taskbar entry: a pinned app and/or the windows of a running app.
Item {
    id: btn
    required property int index
    required property string appId
    required property string name
    required property string iconName
    required property bool pinned
    required property bool running
    required property int windowCount
    required property bool active
    required property bool minimized
    required property bool attention
    required property string title
    required property var actions
    property TasksModel tasks
    property bool vertical: false
    property int size: 40

    width: size
    height: size
    Accessible.role: Accessible.Button
    Accessible.name: name + (running ? ", " + windowCount + (windowCount === 1 ? " window" : " windows") : "")

    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: Theme.radius
        color: btn.active ? Qt.alpha(Theme.accent, 0.16) : (mouse.containsMouse ? Theme.hover : "transparent")
        Behavior on color { ColorAnimation { duration: Theme.animation } }
    }

    NxIcon {
        anchors.centerIn: parent
        name: btn.iconName
        size: Math.round(btn.size * 0.6)
        opacity: btn.minimized ? 0.6 : 1
        scale: mouse.pressed ? 0.92 : 1
        Behavior on scale { NumberAnimation { duration: 80 } }
    }

    // Running indicator: a short bar per state, along the edge facing the screen edge.
    Rectangle {
        visible: btn.running
        readonly property int len: btn.active ? Math.round(btn.size * 0.45) : (btn.windowCount > 1 ? 12 : 6)
        width: btn.vertical ? 3 : len
        height: btn.vertical ? len : 3
        radius: 1.5
        color: btn.attention ? Theme.warn : (btn.active ? Theme.accent : Theme.muted)
        x: btn.vertical ? 1 : (btn.width - width) / 2
        y: btn.vertical ? (btn.height - height) / 2 : btn.height - height - 1
        Behavior on width { NumberAnimation { duration: Theme.animation } }
        Behavior on height { NumberAnimation { duration: Theme.animation } }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        onClicked: (m) => {
            if (m.button === Qt.MiddleButton) btn.tasks.newInstance(btn.index)
            else if (m.button === Qt.RightButton) menuLoader.open()
            else btn.tasks.activate(btn.index)
        }
    }

    // Drop files on a task to open them with that app.
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: (drop) => { if (drop.hasUrls) btn.tasks.launchWithUrls(btn.index, drop.urls) }
    }

    NxToolTip {
        visible: mouse.containsMouse && !menuLoader.item?.visible
        text: btn.running && btn.title.length ? btn.name + " — " + btn.title : btn.name
    }

    Loader {
        id: menuLoader
        active: false
        function open() { active = true; item.windows = btn.tasks.windows(btn.index); item.popup() }
        sourceComponent: NxMenu {
            id: menu
            property var windows: []
            onClosed: menuLoader.active = false

            Repeater {
                model: menu.windows.length > 1 ? menu.windows : []
                delegate: NxMenuItem {
                    required property var modelData
                    text: modelData.title
                    iconName: modelData.active ? "checkmark" : ""
                    onTriggered: btn.tasks.activateWindow(modelData.uuid)
                }
            }
            NxMenuSeparator { visible: menu.windows.length > 1 }

            Repeater {
                model: btn.actions
                delegate: NxMenuItem {
                    required property var modelData
                    text: modelData.text
                    iconName: modelData.icon
                    onTriggered: btn.tasks.runAction(btn.index, modelData.name)
                }
            }
            NxMenuSeparator { visible: btn.actions.length > 0 }

            NxMenuItem {
                text: btn.running ? "New Window" : "Open"
                iconName: btn.iconName
                onTriggered: btn.tasks.newInstance(btn.index)
            }
            NxMenuItem {
                text: btn.pinned ? "Unpin from Taskbar" : "Pin to Taskbar"
                iconName: btn.pinned ? "window-unpin" : "window-pin"
                enabled: btn.appId.indexOf("window:") !== 0
                onTriggered: btn.tasks.togglePinned(btn.index)
            }
            NxMenuItem {
                visible: btn.pinned && btn.index > 0
                text: "Move Left"
                iconName: "go-previous"
                onTriggered: btn.tasks.movePinned(btn.index, btn.index - 1)
            }
            NxMenuItem {
                visible: btn.pinned
                text: "Move Right"
                iconName: "go-next"
                onTriggered: btn.tasks.movePinned(btn.index, btn.index + 1)
            }
            NxMenuSeparator { visible: btn.running }
            NxMenuItem {
                visible: btn.running
                text: btn.windowCount > 1 ? "Close All Windows" : "Close"
                iconName: "window-close"
                onTriggered: btn.tasks.closeAll(btn.index)
            }
        }
    }
}
