import QtQuick
import Nexus.Core
import Nexus.UI

// Time and date in the user's locale format. Click for the calendar.
Item {
    id: clock
    property bool vertical: false
    property string edge: "bottom"
    property date now: new Date()
    implicitWidth: col.implicitWidth + 2 * Theme.pad
    implicitHeight: col.implicitHeight + 8
    Accessible.role: Accessible.Button
    Accessible.name: time.text + ", " + day.text
    function toggleCalendar() { calendar.visible ? calendar.close() : calendar.openAt(clock, edge) }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: clock.now = new Date()
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: calendar.visible ? Qt.alpha(Theme.accent, 0.18) : mouse.containsMouse ? Theme.hover : "transparent"
    }
    MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: clock.toggleCalendar() }

    Column {
        id: col
        anchors.centerIn: parent
        NxText {
            id: time
            anchors.horizontalCenter: parent.horizontalCenter
            strong: true
            // Locale short format (12/24 h as the locale says), seconds only if asked.
            readonly property string fmt: {
                let f = Qt.locale().timeFormat(Locale.ShortFormat)
                if (Config.showSeconds && f.indexOf("ss") < 0) f = f.replace("mm", "mm:ss")
                if (!Config.showSeconds) f = f.replace(/[:.]ss/, "")
                return f
            }
            text: clock.now.toLocaleTimeString(Qt.locale(), fmt)
        }
        NxText {
            id: day
            anchors.horizontalCenter: parent.horizontalCenter
            secondary: true
            font.pixelSize: Theme.fontSize - 2
            text: clock.vertical ? clock.now.toLocaleDateString(Qt.locale(), "d MMM")
                                 : clock.now.toLocaleDateString(Qt.locale(), "ddd d MMM")
        }
    }

    CalendarPopup { id: calendar; now: clock.now }
}
