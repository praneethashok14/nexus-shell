import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// NEXUS Control Centre: quick toggles, volume and brightness, Wi-Fi and
// Bluetooth lists, Ask NEXUS, and the session buttons.
NxPopup {
    id: cc
    width: 360
    property string page: "main" // main | wifi | bluetooth | audio | power
    onAboutToShow: page = "main"

    contentItem: Item {
        implicitWidth: 336
        implicitHeight: stack.implicitHeight
        ColumnLayout {
            id: stack
            width: parent.width
            spacing: Theme.gap

            // --- header: NEXUS + Ask NEXUS -------------------------------------
            RowLayout {
                visible: cc.page === "main"
                spacing: 8
                Image { source: "qrc:/qt/qml/Nexus/Core/nexus-logo.png"; sourceSize: Qt.size(28, 28); Layout.preferredWidth: 28; Layout.preferredHeight: 28 }
                NxTextField {
                    id: ask
                    Layout.fillWidth: true
                    placeholderText: Hub.installed ? "Ask NEXUS anything…" : "NEXUS Hub is not installed"
                    enabled: Hub.installed
                    onAccepted: { if (text.trim().length) { Hub.ask(text.trim()); text = ""; cc.close() } }
                }
            }

            // --- quick toggles ---------------------------------------------------
            GridLayout {
                visible: cc.page === "main"
                columns: 2
                columnSpacing: 8
                rowSpacing: 8
                Layout.fillWidth: true
                NxTile {
                    Layout.fillWidth: true
                    visible: Network.hasWifi
                    icon: Network.wifiEnabled ? "network-wireless" : "network-wireless-disconnected"
                    title: "Wi-Fi"
                    subtitle: !Network.wifiEnabled ? "Off" : (Network.connected ? Network.connectionName : "Not connected")
                    checked: Network.wifiEnabled
                    expandable: true
                    onToggled: Network.wifiEnabled = !Network.wifiEnabled
                    onExpand: { Network.scan(); cc.page = "wifi" }
                }
                NxTile {
                    Layout.fillWidth: true
                    visible: !Network.hasWifi
                    icon: Network.iconName
                    title: "Network"
                    subtitle: Network.connected ? Network.connectionName : "Not connected"
                    checked: Network.connected
                    onToggled: Launcher.openSystemSettings("kcm_networkmanagement")
                }
                NxTile {
                    Layout.fillWidth: true
                    visible: Bluetooth.available
                    icon: "preferences-system-bluetooth"
                    title: "Bluetooth"
                    subtitle: !Bluetooth.enabled ? "Off" : Bluetooth.connectedCount > 0 ? Bluetooth.connectedCount + " connected" : "On"
                    checked: Bluetooth.enabled
                    expandable: true
                    onToggled: Bluetooth.enabled = !Bluetooth.enabled
                    onExpand: cc.page = "bluetooth"
                }
                NxTile {
                    Layout.fillWidth: true
                    icon: "notifications-disabled"
                    title: "Do Not Disturb"
                    subtitle: Notifications.dnd ? (Notifications.dndReason || "On") : "Off"
                    checked: Notifications.dnd
                    onToggled: Notifications.dnd = !Notifications.dnd
                }
                NxTile {
                    Layout.fillWidth: true
                    visible: Network.available
                    icon: "network-flightmode-on"
                    title: "Airplane mode"
                    subtitle: Network.airplaneMode ? "On" : "Off"
                    checked: Network.airplaneMode
                    onToggled: { Network.airplaneMode = !Network.airplaneMode; if (Bluetooth.available) Bluetooth.enabled = !Network.airplaneMode }
                }
                NxTile {
                    Layout.fillWidth: true
                    visible: Power.profiles.length > 0
                    icon: Power.profile === "performance" ? "power-profile-performance-symbolic"
                        : Power.profile === "power-saver" ? "power-profile-power-saver-symbolic" : "power-profile-balanced-symbolic"
                    title: "Power mode"
                    subtitle: Power.profile === "power-saver" ? "Power saver" : Power.profile === "performance" ? "Performance" : "Balanced"
                    checked: Power.profile !== "balanced"
                    onToggled: {
                        const i = Power.profiles.indexOf(Power.profile)
                        Power.profile = Power.profiles[(i + 1) % Power.profiles.length]
                    }
                }
            }

            // --- sliders -----------------------------------------------------
            RowLayout {
                visible: cc.page === "main" && Audio.available
                spacing: 6
                NxButton { icon: Audio.iconName; iconSize: 18; implicitWidth: 32; onClicked: Audio.muted = !Audio.muted; Accessible.name: "Mute" }
                NxSlider {
                    Layout.fillWidth: true
                    to: 100
                    value: Audio.volume
                    onMoved: Audio.volume = value
                    Accessible.name: "Volume"
                }
                NxText { text: Audio.volume + "%"; secondary: true; Layout.preferredWidth: 38 }
                NxButton { icon: "go-next"; iconSize: 14; implicitWidth: 28; onClicked: cc.page = "audio"; Accessible.name: "Sound output" }
            }
            RowLayout {
                visible: cc.page === "main" && Power.hasBrightness
                spacing: 6
                NxIcon { name: "brightness-high"; size: 18; Layout.preferredWidth: 32 }
                NxSlider {
                    Layout.fillWidth: true
                    from: 1
                    to: 100
                    value: Power.brightness
                    onMoved: Power.brightness = value
                    Accessible.name: "Brightness"
                }
                NxText { text: Power.brightness + "%"; secondary: true; Layout.preferredWidth: 38 }
            }

            // --- battery -----------------------------------------------------
            RowLayout {
                visible: cc.page === "main" && Power.hasBattery
                NxIcon { name: Power.batteryIcon; size: 18 }
                NxText {
                    Layout.fillWidth: true
                    text: "Battery " + Power.percent + "%" + (Power.charging ? ", charging" : Power.pluggedIn ? ", plugged in" : "")
                }
                NxButton { text: "Power settings"; onClicked: { cc.close(); Launcher.openSystemSettings("kcm_powerdevilprofilesconfig") } }
            }

            // --- Wi-Fi page ---------------------------------------------------
            SubHeader { visible: cc.page === "wifi"; title: "Wi-Fi"; toggle: true; toggleOn: Network.wifiEnabled; onToggleClicked: Network.wifiEnabled = !Network.wifiEnabled }
            Repeater {
                model: cc.page === "wifi" ? Network.wifiNetworks : []
                delegate: ListRow {
                    required property var modelData
                    icon: "network-wireless-signal-" + (modelData.strength >= 75 ? "excellent" : modelData.strength >= 50 ? "good" : modelData.strength >= 25 ? "ok" : "weak") + (modelData.secure ? "-secure" : "")
                    fallbackIcon: "network-wireless"
                    title: modelData.ssid
                    subtitle: modelData.active ? "Connected" : modelData.known ? "Saved" : (modelData.secure ? "Secured" : "Open")
                    actionText: modelData.active ? "Disconnect" : "Connect"
                    highlighted: modelData.active
                    onAction: modelData.active ? Network.disconnectWifi() : Network.connectTo(modelData.ssid)
                }
            }
            NxText { visible: cc.page === "wifi" && Network.wifiNetworks.length === 0; text: Network.wifiEnabled ? "Searching for networks…" : "Wi-Fi is off"; secondary: true }
            NxButton { visible: cc.page === "wifi"; Layout.fillWidth: true; text: "Network settings"; onClicked: { cc.close(); Launcher.openSystemSettings("kcm_networkmanagement") } }

            // --- Bluetooth page -------------------------------------------------
            SubHeader { visible: cc.page === "bluetooth"; title: "Bluetooth"; toggle: true; toggleOn: Bluetooth.enabled; onToggleClicked: Bluetooth.enabled = !Bluetooth.enabled }
            Repeater {
                model: cc.page === "bluetooth" ? Bluetooth.devices : []
                delegate: ListRow {
                    required property var modelData
                    icon: modelData.icon
                    title: modelData.name
                    subtitle: modelData.connected ? "Connected" : "Paired"
                    actionText: modelData.connected ? "Disconnect" : "Connect"
                    highlighted: modelData.connected
                    onAction: Bluetooth.toggleDevice(modelData.address)
                }
            }
            NxText { visible: cc.page === "bluetooth" && Bluetooth.devices.length === 0; text: "No paired devices"; secondary: true }
            NxButton { visible: cc.page === "bluetooth"; Layout.fillWidth: true; text: "Pair a new device…"; onClicked: { cc.close(); Launcher.openSystemSettings("kcm_bluetooth") } }

            // --- Sound page -------------------------------------------------
            SubHeader { visible: cc.page === "audio"; title: "Sound output" }
            Repeater {
                model: cc.page === "audio" ? Audio.outputs : []
                delegate: ListRow {
                    required property var modelData
                    icon: "audio-card"
                    title: modelData.label
                    highlighted: modelData.current
                    actionText: modelData.current ? "" : "Use"
                    onAction: Audio.setDefaultOutput(modelData.name)
                }
            }
            RowLayout {
                visible: cc.page === "audio" && Audio.micAvailable
                NxIcon { name: Audio.micMuted ? "microphone-sensitivity-muted" : "audio-input-microphone"; size: 18 }
                NxText { text: "Microphone"; Layout.fillWidth: true }
                NxSwitch { checked: !Audio.micMuted; onToggled: Audio.micMuted = !Audio.micMuted }
            }
            NxButton { visible: cc.page === "audio"; Layout.fillWidth: true; text: "Sound settings"; onClicked: { cc.close(); Launcher.openSystemSettings("kcm_pulseaudio") } }

            // --- footer: session ------------------------------------------------
            Rectangle { visible: cc.page === "main"; Layout.fillWidth: true; height: 1; color: Theme.border }
            RowLayout {
                visible: cc.page === "main"
                spacing: 4
                NxButton { icon: "configure"; iconSize: 18; implicitWidth: 34; tooltip: "NEXUS Settings"; Accessible.name: "NEXUS Settings"; onClicked: { cc.close(); Launcher.openNexusSettings("") } }
                NxButton { icon: "nexus"; iconSize: 18; implicitWidth: 34; visible: Hub.installed; Accessible.name: "NEXUS Dashboard"; onClicked: { cc.close(); Hub.openDashboard("") } }
                Item { Layout.fillWidth: true }
                NxButton { icon: "system-lock-screen"; iconSize: 18; implicitWidth: 34; Accessible.name: "Lock"; onClicked: { cc.close(); Session.lock() } }
                NxButton { icon: "system-suspend"; iconSize: 18; implicitWidth: 34; Accessible.name: "Sleep"; onClicked: { cc.close(); Session.suspend() } }
                NxButton { icon: "system-log-out"; iconSize: 18; implicitWidth: 34; Accessible.name: "Log out"; onClicked: { cc.close(); Session.logout() } }
                NxButton { icon: "system-reboot"; iconSize: 18; implicitWidth: 34; Accessible.name: "Restart"; onClicked: { cc.close(); Session.reboot() } }
                NxButton { icon: "system-shutdown"; iconSize: 18; implicitWidth: 34; Accessible.name: "Shut down"; onClicked: { cc.close(); Session.shutdown() } }
            }
        }
    }

    component SubHeader: RowLayout {
        id: sh
        property string title
        property bool toggle: false
        property bool toggleOn: false
        signal toggleClicked()
        Layout.fillWidth: true
        NxButton { icon: "go-previous"; iconSize: 16; implicitWidth: 30; onClicked: cc.page = "main"; Accessible.name: "Back" }
        NxText { text: sh.title; strong: true; font.pixelSize: Theme.fontSize + 2; Layout.fillWidth: true }
        NxSwitch { visible: sh.toggle; checked: sh.toggleOn; onToggled: sh.toggleClicked() }
    }

    component ListRow: Rectangle {
        id: lr
        property string icon
        property string fallbackIcon
        property string title
        property string subtitle
        property string actionText
        property bool highlighted: false
        signal action()
        Layout.fillWidth: true
        implicitHeight: 44
        radius: Theme.radius
        color: highlighted ? Qt.alpha(Theme.accent, 0.12) : (rowHover.hovered ? Theme.hover : "transparent")
        HoverHandler { id: rowHover }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 4
            NxIcon { name: lr.icon; size: 20 }
            ColumnLayout {
                spacing: 0
                Layout.fillWidth: true
                NxText { text: lr.title; Layout.fillWidth: true; strong: lr.highlighted }
                NxText { text: lr.subtitle; secondary: true; visible: text.length > 0; font.pixelSize: Theme.fontSize - 2 }
            }
            NxButton { visible: lr.actionText.length > 0 && (rowHover.hovered || lr.highlighted); text: lr.actionText; onClicked: lr.action() }
        }
    }
}
