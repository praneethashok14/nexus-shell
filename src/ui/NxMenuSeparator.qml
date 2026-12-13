import QtQuick
import QtQuick.Controls.Basic as T
import Nexus.Core

T.MenuSeparator {
    height: visible ? implicitHeight : 0
    topPadding: 4
    bottomPadding: 4
    contentItem: Rectangle { implicitHeight: 1; color: Theme.border }
}
