import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import Nexus.Core
import Nexus.Services
import Nexus.UI

Page {
    id: page
    title: "Desktop & wallpaper"

    Section {
        title: "Wallpaper"
        Rectangle {
            Layout.fillWidth: true
            Layout.margins: 8
            Layout.preferredHeight: width * 9 / 16 > 260 ? 260 : width * 9 / 16
            radius: Theme.radius
            border.color: Theme.border
            color: Config.wallpaperColor.length ? Config.wallpaperColor : (Theme.dark ? "#1f2225" : "#d9dde1")
            clip: true
            Image {
                anchors.fill: parent
                anchors.margins: 1
                source: Config.wallpaper
                fillMode: Image.PreserveAspectCrop
                sourceSize: Qt.size(800, 450)
                asynchronous: true
            }
        }
        SettingRow {
            label: "Picture"
            description: Config.wallpaper.length ? decodeURIComponent(Config.wallpaper.replace("file://", "")) : "None (plain colour)"
            Row {
                spacing: 6
                NxButton { text: "Choose…"; onClicked: picker.open() }
                NxButton { text: "Remove"; visible: Config.wallpaper.length > 0; onClicked: Config.reset("Desktop", "Wallpaper") }
            }
        }
        SettingRow {
            label: "Colour"
            description: "Shown behind the picture, or on its own."
            Row {
                spacing: 6
                Repeater {
                    model: ["", "#1f2225", "#2a2e32", "#d9dde1", "#1d3b53", "#2d4a3e", "#4a2d3e"]
                    delegate: Rectangle {
                        required property string modelData
                        width: 26; height: 26; radius: 13
                        color: modelData.length ? modelData : (Theme.dark ? "#1f2225" : "#d9dde1")
                        border.width: Config.wallpaperColor === modelData ? 2 : 1
                        border.color: Config.wallpaperColor === modelData ? Theme.accent : Theme.border
                        NxText { anchors.centerIn: parent; text: "A"; visible: parent.modelData === ""; font.pixelSize: 10; color: Theme.muted }
                        MouseArea { anchors.fill: parent; onClicked: parent.modelData.length ? Config.setValue("Desktop", "WallpaperColor", parent.modelData) : Config.reset("Desktop", "WallpaperColor") }
                    }
                }
            }
        }
    }

    Section {
        title: "Desktop"
        SettingRow {
            label: "Show files from the Desktop folder"
            description: Files.desktopDir
            NxSwitch { checked: Config.desktopIcons; onToggled: Config.setValue("Desktop", "ShowIcons", !Config.desktopIcons) }
        }
    }

    FileDialog {
        id: picker
        title: "Choose a wallpaper"
        nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.bmp *.svg)"]
        currentFolder: "file:///usr/share/wallpapers"
        onAccepted: Config.setValue("Desktop", "Wallpaper", selectedFile.toString().replace("file://", ""))
    }
}
