/*
 * NEXUS lock screen. Only the look is NEXUS: locking, input grabbing and
 * authentication are KDE's screen locker (kscreenlocker_greet + PAM), which
 * loads this file in NEXUS sessions. It never sees or stores the password
 * beyond handing it to the authenticator.
 * SPDX-License-Identifier: MIT
 */
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as T

Item {
    id: root
    property bool locked: false
    property bool capsLockOn: false
    signal unlockRequested()

    // NEXUS design tokens (dark), the same as NEXUS Hub's app.css.
    readonly property color bg: "#1b1e20"
    readonly property color surface: "#232629"
    readonly property color surface2: "#2a2e32"
    readonly property color border: "#3b4045"
    readonly property color text: "#fcfcfc"
    readonly property color muted: "#a1a9b1"
    readonly property color accent: "#3daee9"
    readonly property color danger: "#da4453"
    property date now: new Date()
    property string message: ""

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#1f2326" }
            GradientStop { position: 1; color: root.bg }
        }
    }

    Timer { interval: 1000; running: true; repeat: true; onTriggered: root.now = new Date() }

    ColumnLayout {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.12
        spacing: 4
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
            color: root.text
            font.pixelSize: 72
            font.weight: Font.Light
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
            color: root.muted
            font.pixelSize: 18
        }
    }

    Rectangle {
        id: card
        visible: root.locked
        anchors.centerIn: parent
        anchors.verticalCenterOffset: parent.height * 0.08
        width: 360
        height: col.implicitHeight + 48
        radius: 6
        color: root.surface
        border.color: root.border

        ColumnLayout {
            id: col
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            Image {
                Layout.alignment: Qt.AlignHCenter
                source: kscreenlocker_userImage.length ? kscreenlocker_userImage : "nexus-logo.png"
                sourceSize: Qt.size(160, 160)
                Layout.preferredWidth: 80
                Layout.preferredHeight: 80
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: kscreenlocker_userName.length ? kscreenlocker_userName : "Locked"
                color: root.text
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            T.TextField {
                id: password
                Layout.fillWidth: true
                implicitHeight: 38
                echoMode: TextInput.Password
                placeholderText: "Password"
                placeholderTextColor: root.muted
                color: root.text
                enabled: !authenticator.busy
                focus: true
                leftPadding: 12
                font.pixelSize: 14
                background: Rectangle {
                    radius: 6
                    color: root.surface2
                    border.color: password.activeFocus ? root.accent : root.border
                }
                Keys.onReturnPressed: authenticator.startAuthenticating()
                Keys.onEnterPressed: authenticator.startAuthenticating()
                Keys.onEscapePressed: password.text = ""
                Accessible.name: "Password"
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                visible: text.length > 0
                text: root.message.length ? root.message : (root.capsLockOn ? "Caps Lock is on" : "")
                color: root.message.length ? root.danger : root.muted
                wrapMode: Text.Wrap
            }
            T.Button {
                id: unlock
                Layout.fillWidth: true
                implicitHeight: 38
                enabled: !authenticator.busy
                onClicked: authenticator.startAuthenticating()
                contentItem: Text {
                    text: authenticator.busy ? "Checking…" : "Unlock"
                    color: "#ffffff"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { radius: 6; color: unlock.down ? Qt.darker(root.accent, 1.2) : root.accent }
                Accessible.name: "Unlock"
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                visible: (authenticator.authenticatorTypes & 1) !== 0
                text: "You can also use your fingerprint"
                color: root.muted
                font.pixelSize: 12
            }
        }
    }

    Row {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 24
        spacing: 8
        Image { source: "nexus-logo.png"; sourceSize: Qt.size(40, 40); width: 20; height: 20; anchors.verticalCenter: parent.verticalCenter }
        Text { text: "NEXUS"; color: root.muted; font.pixelSize: 13; anchors.verticalCenter: parent.verticalCenter }
    }

    Connections {
        target: authenticator
        function onFailed() { root.message = "That password didn't work. Try again."; password.selectAll(); password.forceActiveFocus() }
        function onErrorMessageChanged() { if (authenticator.errorMessage.length) root.message = authenticator.errorMessage }
        function onInfoMessageChanged() { if (authenticator.infoMessage.length) root.message = authenticator.infoMessage }
        function onPromptForSecretChanged() { authenticator.respond(password.text) }
        function onBusyChanged() { if (!authenticator.busy) password.forceActiveFocus() }
        function onSucceeded() { Qt.quit() }
    }
    Component.onCompleted: password.forceActiveFocus()
}
