import QtQuick
import QtQuick.Layouts
import Nexus.Core

// An icon from the user's icon theme (image://icon/<name>) or a file URL.
Image {
    property string name
    property int size: 22
    width: size
    height: size
    // Layouts size items by their implicit size, which for an Image is the pixmap's
    // size. The pixmap is loaded at size x screen scale, so on a scaled screen
    // (125 %, 200 %) icons inside a layout came out that much bigger.
    Layout.preferredWidth: size
    Layout.preferredHeight: size
    sourceSize: Qt.size(size * Screen.devicePixelRatio, size * Screen.devicePixelRatio)
    source: name.length === 0 ? "" : (name.indexOf("/") >= 0 ? name : "image://icon/" + name + "?v=" + Theme.iconEpoch)
    fillMode: Image.PreserveAspectFit
    smooth: true
    asynchronous: true
}
