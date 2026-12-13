import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

Page {
    title: "System"
    subtitle: "Hardware and system settings use KDE's settings modules, which NEXUS shares with Plasma."

    readonly property var groups: [
        { t: "Hardware", items: [
            { m: "kcm_kscreen", t: "Displays", i: "preferences-desktop-display" },
            { m: "kcm_pulseaudio", t: "Sound", i: "preferences-desktop-sound" },
            { m: "kcm_networkmanagement", t: "Wi-Fi & network", i: "preferences-system-network" },
            { m: "kcm_bluetooth", t: "Bluetooth", i: "preferences-system-bluetooth" },
            { m: "kcm_powerdevilprofilesconfig", t: "Power", i: "preferences-system-power-management" },
            { m: "kcm_keyboard", t: "Keyboard", i: "preferences-desktop-keyboard" },
            { m: "kcm_mouse", t: "Mouse", i: "preferences-desktop-mouse" },
            { m: "kcm_touchpad", t: "Touchpad", i: "input-touchpad" },
            { m: "kcm_printer_manager", t: "Printers", i: "printer" } ] },
        { t: "Personal", items: [
            { m: "kcm_users", t: "Users", i: "system-users" },
            { m: "kcm_regionandlang", t: "Region & language", i: "preferences-desktop-locale" },
            { m: "kcm_clock", t: "Date & time", i: "preferences-system-time" },
            { m: "kcm_componentchooser", t: "Default apps", i: "preferences-desktop-default-applications" },
            { m: "kcm_autostart", t: "Autostart", i: "system-run" },
            { m: "kcm_screenlocker", t: "Screen locking", i: "system-lock-screen" } ] },
        { t: "Look & windows", items: [
            { m: "kcm_icons", t: "Icons", i: "preferences-desktop-icons" },
            { m: "kcm_fonts", t: "Fonts", i: "preferences-desktop-font" },
            { m: "kcm_cursortheme", t: "Cursors", i: "preferences-desktop-cursors" },
            { m: "kcm_kwinoptions", t: "Window behaviour", i: "preferences-system-windows-actions" },
            { m: "kcm_kwin_effects", t: "Desktop effects", i: "preferences-desktop-effects" },
            { m: "kcm_keys", t: "Shortcuts", i: "preferences-desktop-keyboard-shortcut" } ] }
    ]

    Repeater {
        model: groups
        delegate: Section {
            id: sec
            required property var modelData
            visible: modelData.items.some(x => Launcher.hasSettingsModule(x.m))
            title: modelData.t
            GridLayout {
                Layout.fillWidth: true
                Layout.margins: 8
                columns: 3
                columnSpacing: 8
                rowSpacing: 8
                Repeater {
                    model: sec.modelData.items.filter(x => Launcher.hasSettingsModule(x.m))
                    delegate: NxButton {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 40
                        icon: modelData.i
                        text: modelData.t
                        iconSize: 18
                        onClicked: Launcher.openSystemSettings(modelData.m)
                    }
                }
            }
        }
    }
}
