import QtQuick
import Nexus.Core

// Text in the NEXUS type scale (Hub: 14px body, 13px compact; h3 600 weight).
Text {
    property bool secondary: false
    property bool strong: false
    color: secondary ? Theme.muted : Theme.text
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSize
    font.weight: strong ? Font.DemiBold : Font.Normal
    elide: Text.ElideRight
    verticalAlignment: Text.AlignVCenter
    renderType: Text.NativeRendering
}
