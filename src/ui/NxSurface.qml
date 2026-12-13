import QtQuick
import Nexus.Core

// A NEXUS surface (card, panel, popup): solid surface colour, 1px border, 6px radius.
Rectangle {
    color: Theme.surface
    border.color: Theme.border
    border.width: 1
    radius: Theme.radius
}
