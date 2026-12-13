import QtQuick
import QtQuick.Controls.Basic as T
import QtQuick.Layouts
import Nexus.Core
import Nexus.UI

// Month calendar from the clock. Week start and day names follow the locale.
NxPopup {
    id: pop
    property date now: new Date()
    property int month: now.getMonth()
    property int year: now.getFullYear()
    onAboutToShow: { month = now.getMonth(); year = now.getFullYear() }
    function shift(d) {
        let m = month + d, y = year
        if (m < 0) { m = 11; y-- } else if (m > 11) { m = 0; y++ }
        month = m; year = y
    }

    contentItem: ColumnLayout {
        spacing: Theme.gap
        NxText {
            text: pop.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
            strong: true
            font.pixelSize: Theme.fontSize + 2
        }
        RowLayout {
            NxButton { icon: "go-previous"; iconSize: 16; implicitWidth: 30; onClicked: pop.shift(-1); Accessible.name: "Previous month" }
            NxText {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                strong: true
                text: Qt.locale().standaloneMonthName(pop.month) + " " + pop.year
            }
            NxButton { icon: "go-next"; iconSize: 16; implicitWidth: 30; onClicked: pop.shift(1); Accessible.name: "Next month" }
        }
        T.DayOfWeekRow {
            locale: Qt.locale()
            Layout.fillWidth: true
            delegate: NxText {
                required property string shortName
                text: shortName
                secondary: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Theme.fontSize - 2
            }
        }
        T.MonthGrid {
            id: grid
            month: pop.month
            year: pop.year
            locale: Qt.locale()
            Layout.fillWidth: true
            implicitWidth: 7 * 36
            delegate: Rectangle {
                required property var model
                readonly property bool today: model.today
                implicitWidth: 34
                implicitHeight: 30
                radius: Theme.radius
                color: today ? Theme.accent : "transparent"
                NxText {
                    anchors.centerIn: parent
                    text: model.day
                    color: today ? Theme.accentFg : (model.month === pop.month ? Theme.text : Theme.muted)
                    strong: today
                }
            }
        }
        NxButton {
            Layout.fillWidth: true
            text: "Today"
            visible: pop.month !== pop.now.getMonth() || pop.year !== pop.now.getFullYear()
            onClicked: { pop.month = pop.now.getMonth(); pop.year = pop.now.getFullYear() }
        }
        NxButton {
            Layout.fillWidth: true
            icon: "preferences-system-time"
            text: "Date & time settings"
            iconSize: 16
            onClicked: { pop.close(); Launcher.openSystemSettings("kcm_clock") }
        }
    }
}
