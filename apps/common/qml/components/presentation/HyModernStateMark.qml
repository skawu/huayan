pragma ComponentBehavior: Bound
import QtQuick
import "HyModernPresentation.js" as Modern

Item {
    id: root
    property var presentation: ({ state: "unknown", tone: "neutral" })
    property color foreground: Modern.palette("graphite").neutral
    property color surface: Modern.palette("graphite").surface
    readonly property string glyph: Modern.glyph(presentation)
    implicitWidth: 22
    implicitHeight: 22
    Rectangle {
        anchors.centerIn: parent
        width: Math.max(4, Math.min(root.width, root.height) - (rotation ? 6 : 2))
        height: width
        rotation: root.presentation.state === "warning" ? 45 : 0
        radius: root.presentation.state === "normal" ? width / 2 : root.presentation.state === "alarm" ? 3 : 1
        color: "transparent"
        border.color: root.foreground
        border.width: 2
    }
    Text {
        anchors.centerIn: parent
        text: root.glyph
        color: root.foreground
        font.bold: true
        font.pixelSize: 14
    }
}
