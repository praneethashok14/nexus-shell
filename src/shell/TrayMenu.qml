import QtQuick
import Nexus.Core
import Nexus.Services
import Nexus.UI

// A tray app's menu (com.canonical.dbusmenu), built from TrayModel.menu().
NxMenu {
    id: menu
    property string trayKey
    property var created: []

    function clear() {
        for (const o of created) { menu.removeItem(o); o.destroy() }
        created = []
    }
    function build(items) {
        clear()
        const list = []
        for (const it of items) {
            if (!it.visible) continue
            let o
            if (it.separator) {
                o = sepComponent.createObject(null)
                menu.addItem(o)
            } else if (it.children && it.children.length) {
                o = Qt.createComponent("Nexus.Shell", "TrayMenu").createObject(null, { trayKey: menu.trayKey, title: it.label })
                o.build(it.children)
                menu.addMenu(o)
            } else {
                o = itemComponent.createObject(null, { text: it.label, iconName: it.icon || "", enabled: it.enabled,
                                                       checkable: it.checkable, checked: it.checked, menuId: it.id })
                menu.addItem(o)
            }
            list.push(o)
        }
        created = list
    }

    Component { id: sepComponent; NxMenuSeparator {} }
    Component {
        id: itemComponent
        NxMenuItem {
            property int menuId
            onTriggered: TrayModel.menuEvent(menu.trayKey, menuId)
        }
    }
}
