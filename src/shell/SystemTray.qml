import QtQuick
import QtQuick.Layouts
import Nexus.Core
import Nexus.Services
import Nexus.UI

// Status icons of running apps (StatusNotifierItem), e.g. Steam, Discord, KDE Connect.
GridLayout {
    id: tray
    property bool vertical: false
    property int buttonSize: 32
    property string edge: "bottom"
    flow: vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
    rowSpacing: 2
    columnSpacing: 2
    visible: rep.count > 0

    Repeater {
        id: rep
        model: TrayModel
        delegate: NxButton {
            id: btn
            required property string key
            required property string title
            required property string status
            required property string iconSource
            required property string tooltip
            required property bool hasMenu
            visible: status !== "Passive"
            icon: iconSource
            iconSize: 16  // app icons fill their whole canvas; 16 matches the symbolic panel icons
            active: status === "NeedsAttention"
            Layout.preferredWidth: tray.buttonSize
            Layout.preferredHeight: tray.buttonSize
            Accessible.name: title

            function globalPos() { const p = btn.mapToGlobal(btn.width / 2, btn.height / 2); return Qt.point(Math.round(p.x), Math.round(p.y)) }
            onClicked: { const p = globalPos(); TrayModel.activate(key, p.x, p.y) }
            onRightClicked: {
                if (hasMenu) {
                    const items = TrayModel.menu(key, 0)
                    if (items.length) { menu.build(items); menu.popup(btn, 0, tray.edge === "bottom" ? -menu.implicitHeight : btn.height); return }
                }
                const p = globalPos(); TrayModel.contextMenu(key, p.x, p.y)
            }
            TapHandler { acceptedButtons: Qt.MiddleButton; onTapped: { const p = btn.globalPos(); TrayModel.secondaryActivate(btn.key, p.x, p.y) } }
            WheelHandler { onWheel: (e) => TrayModel.scroll(btn.key, e.angleDelta.y !== 0 ? e.angleDelta.y : e.angleDelta.x, e.angleDelta.y === 0) }
            HoverHandler { id: hov }
            NxToolTip { visible: hov.hovered && !menu.visible; text: btn.tooltip.length ? btn.tooltip : btn.title }

            TrayMenu { id: menu; trayKey: btn.key }
        }
    }
}
