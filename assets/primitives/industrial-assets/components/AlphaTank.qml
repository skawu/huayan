import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.tank"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 160
    readonly property int intrinsicHeight: 120
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "severity", "freshness", "simulation", "online"]
    readonly property var anchors: [
        { name: "inletTop",  x: 0.50, y: 0.00, direction: "top",    purpose: "process" },
        { name: "outletBottom", x: 0.50, y: 1.00, direction: "bottom", purpose: "process" },
        { name: "sidePort",  x: 1.00, y: 0.50, direction: "right",  purpose: "utility" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-tank.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
