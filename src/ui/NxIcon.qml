import QtQuick

// An icon from the user's icon theme (image://icon/<name>) or a file URL.
Image {
    property string name
    property int size: 22
    width: size
    height: size
    sourceSize: Qt.size(size * Screen.devicePixelRatio, size * Screen.devicePixelRatio)
    source: name.length === 0 ? "" : (name.indexOf("/") >= 0 ? name : "image://icon/" + name)
    fillMode: Image.PreserveAspectFit
    smooth: true
    asynchronous: true
}
