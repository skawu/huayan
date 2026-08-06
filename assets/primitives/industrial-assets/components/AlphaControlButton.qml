import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.control-button"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 72
    readonly property int intrinsicHeight: 48
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "online"]
    readonly property var anchors: [
        { name: "center", x: 0.50, y: 0.50, direction: "center", purpose: "power" },
        { name: "mount",  x: 0.50, y: 1.00, direction: "bottom", purpose: "power" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-control-button.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
