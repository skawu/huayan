import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.digital-display"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 110
    readonly property int intrinsicHeight: 52
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "freshness", "online"]
    readonly property var anchors: [
        { name: "mount",  x: 0.50, y: 1.00, direction: "bottom", purpose: "utility" },
        { name: "center", x: 0.50, y: 0.50, direction: "center", purpose: "display" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-digital-display.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
