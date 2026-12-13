import QtQuick
import org.kde.layershell as LayerShell
import Nexus.Core
import Nexus.UI

// NEXUS Desktop: wallpaper and the desktop context menu. Desktop icons,
// wallpaper picker and file-manager drops come in stage 6.
Window {
    id: desk
    required property var modelData        // the QScreen this surface belongs to
    readonly property var targetScreen: modelData

    screen: targetScreen
    visible: true
    title: "NEXUS Desktop"
    width: targetScreen.width
    height: targetScreen.height
    color: Config.wallpaperColor.length ? Config.wallpaperColor : (Theme.dark ? "#1f2225" : "#d9dde1")

    Component.onCompleted: console.info("nexus-shell: desktop on", targetScreen.name, targetScreen.width + "x" + targetScreen.height, "@" + targetScreen.devicePixelRatio)

    LayerShell.Window.scope: "nexus-desktop"
    LayerShell.Window.layer: LayerShell.Window.LayerBackground
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityOnDemand
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
                               | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight

    Image {
        anchors.fill: parent
        visible: status === Image.Ready
        source: Config.wallpaper
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(desk.width * Screen.devicePixelRatio, desk.height * Screen.devicePixelRatio)
        asynchronous: true
        cache: false
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton | Qt.LeftButton
        onClicked: (m) => { if (m.button === Qt.RightButton) menu.popup(m.x, m.y) }
        onPressAndHold: (m) => menu.popup(m.x, m.y)
    }

    NxMenu {
        id: menu
        NxMenuItem { text: "Search…"; iconName: "nexus"; enabled: Hub.installed; onTriggered: Hub.openSearch() }
        NxMenuItem { text: "Open NEXUS Dashboard"; iconName: "nexus"; enabled: Hub.installed; onTriggered: Hub.openDashboard("") }
        NxMenuSeparator {}
        NxMenuItem { text: "Open Terminal"; iconName: "utilities-terminal"; enabled: Launcher.terminal() !== ""; onTriggered: Launcher.openTerminal() }
        NxMenuItem { text: "Open Home Folder"; iconName: "user-home"; onTriggered: Launcher.openHome() }
        NxMenuItem { text: "Display Settings"; iconName: "preferences-desktop-display"; onTriggered: Launcher.openSystemSettings("kcm_kscreen") }
        NxMenuSeparator {}
        NxMenuItem { text: "Lock"; iconName: "system-lock-screen"; onTriggered: Session.lock() }
        NxMenuItem { text: "Log Out"; iconName: "system-log-out"; onTriggered: Session.logout() }
    }
}
