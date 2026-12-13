import QtQuick
import Qt.labs.folderlistmodel
import org.kde.layershell as LayerShell
import Nexus.Core
import Nexus.Services
import Nexus.UI

// NEXUS Desktop: wallpaper, the files of ~/Desktop (first screen), drops, and
// the desktop menu built around NEXUS (Search, Ask, Dashboard, Drop).
Window {
    id: desk
    required property var modelData        // the QScreen this surface belongs to
    required property int index
    readonly property var targetScreen: modelData
    readonly property bool primary: index === 0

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
        onClicked: (m) => { icons.currentIndex = -1; if (m.button === Qt.RightButton) menu.popup(m.x, m.y) }
        onPressAndHold: (m) => menu.popup(m.x, m.y)
    }

    // Files dropped on the desktop are copied to ~/Desktop.
    DropArea {
        anchors.fill: parent
        enabled: desk.primary && Config.desktopIcons
        keys: ["text/uri-list"]
        onDropped: (d) => {
            if (!d.hasUrls) return
            const outside = d.urls.filter(u => !u.toString().startsWith("file://" + Files.desktopDir + "/"))
            if (outside.length) Files.copyTo(outside, "file://" + Files.desktopDir)
            d.accept(Qt.CopyAction)
        }
    }

    FolderListModel {
        id: folder
        folder: desk.primary && Config.desktopIcons ? "file://" + Files.desktopDir : ""
        showDirsFirst: true
        showHidden: false
        sortField: FolderListModel.Name
    }

    GridView {
        id: icons
        visible: desk.primary && Config.desktopIcons
        anchors.fill: parent
        anchors.topMargin: (Config.panelEdge === "top" ? Config.panelSize : 0) + 12
        anchors.bottomMargin: (Config.panelEdge === "bottom" ? Config.panelSize : 0) + 12
        anchors.leftMargin: (Config.panelEdge === "left" ? Config.panelSize : 0) + 12
        anchors.rightMargin: (Config.panelEdge === "right" ? Config.panelSize : 0) + 12
        flow: GridView.FlowTopToBottom
        cellWidth: 100
        cellHeight: 96
        interactive: false
        currentIndex: -1
        keyNavigationEnabled: true
        model: folder
        focus: true
        Keys.onDeletePressed: if (currentItem) Files.trash([currentItem.url])
        Keys.onReturnPressed: if (currentItem) Files.open(currentItem.url)

        delegate: Item {
            id: icon
            required property url fileUrl
            required property string fileName
            required property int index
            readonly property url url: fileUrl
            readonly property bool selected: GridView.isCurrentItem
            width: icons.cellWidth
            height: icons.cellHeight
            Accessible.role: Accessible.Button
            Accessible.name: label.text

            Rectangle {
                anchors.fill: parent
                anchors.margins: 3
                radius: Theme.radius
                color: icon.selected ? Qt.alpha(Theme.accent, 0.35) : (im.containsMouse ? Qt.alpha(Theme.surface, 0.35) : "transparent")
                border.color: icon.selected ? Theme.accent : "transparent"
            }
            NxIcon {
                id: img
                name: Files.iconFor(icon.fileUrl)
                size: 48
                anchors.horizontalCenter: parent.horizontalCenter
                y: 8
            }
            Text {
                id: label
                anchors.top: img.bottom
                anchors.topMargin: 4
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 10
                horizontalAlignment: Text.AlignHCenter
                text: Files.displayName(icon.fileUrl)
                // White with an outline over pictures; plain theme text on a colour.
                color: Config.wallpaper.length ? "white" : Theme.text
                style: Config.wallpaper.length ? Text.Outline : Text.Normal
                styleColor: "#80000000"
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }

            Drag.active: dh.active
            Drag.dragType: Drag.Automatic
            Drag.supportedActions: Qt.CopyAction | Qt.MoveAction | Qt.LinkAction
            Drag.mimeData: { "text/uri-list": icon.fileUrl.toString() }
            Drag.imageSource: img.source

            MouseArea {
                id: im
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: (m) => { icons.currentIndex = icon.index; icons.forceActiveFocus(); if (m.button === Qt.RightButton) fileMenu.popup() }
                onDoubleClicked: Files.open(icon.fileUrl)
            }
            DragHandler { id: dh; target: null }

            NxMenu {
                id: fileMenu
                NxMenuItem { text: "Open"; iconName: "document-open"; onTriggered: Files.open(icon.fileUrl) }
                NxMenuItem { text: "Open With…"; iconName: "system-run"; onTriggered: Files.openWith(icon.fileUrl) }
                NxMenuItem { text: "Show in File Manager"; iconName: "system-file-manager"; onTriggered: Files.showInFolder(icon.fileUrl) }
                NxMenuSeparator {}
                NxMenuItem { text: "Send with NEXUS Drop"; iconName: "document-send"; enabled: Hub.installed; onTriggered: Hub.drop(Files.localPaths([icon.fileUrl])) }
                NxMenuSeparator {}
                NxMenuItem { text: "Move to Trash"; iconName: "user-trash"; onTriggered: Files.trash([icon.fileUrl]) }
            }
        }
    }

    NxMenu {
        id: menu
        NxMenuItem { text: "Search…"; iconName: "nexus"; enabled: Hub.installed; onTriggered: Hub.openSearch() }
        NxMenuItem { text: "Ask NEXUS AI"; iconName: "dialog-messages"; enabled: Hub.installed; onTriggered: Hub.openDashboard("chat") }
        NxMenuItem { text: "Open NEXUS Dashboard"; iconName: "nexus"; enabled: Hub.installed; onTriggered: Hub.openDashboard("") }
        NxMenuSeparator {}
        NxMenuItem { text: "New Folder"; iconName: "folder-new"; visible: desk.primary && Config.desktopIcons; onTriggered: Files.createFolder("file://" + Files.desktopDir, "New Folder") }
        NxMenuItem { text: "Open Terminal"; iconName: "utilities-terminal"; enabled: Launcher.terminal() !== ""; onTriggered: Launcher.openTerminal() }
        NxMenuItem { text: "Open Home Folder"; iconName: "user-home"; onTriggered: Launcher.openHome() }
        NxMenuItem { text: "Overview"; iconName: "view-app-grid-symbolic"; onTriggered: Workspaces.overview() }
        NxMenuSeparator {}
        NxMenuItem { text: "Change Wallpaper…"; iconName: "preferences-desktop-wallpaper"; onTriggered: Launcher.openNexusSettings("desktop") }
        NxMenuItem { text: "Display Settings"; iconName: "preferences-desktop-display"; onTriggered: Launcher.openSystemSettings("kcm_kscreen") }
        NxMenuItem { text: "NEXUS Settings"; iconName: "configure"; onTriggered: Launcher.openNexusSettings("") }
        NxMenuSeparator {}
        NxMenuItem { text: "Lock"; iconName: "system-lock-screen"; onTriggered: Session.lock() }
        NxMenuItem { text: "Log Out"; iconName: "system-log-out"; onTriggered: Session.logout() }
    }
}
