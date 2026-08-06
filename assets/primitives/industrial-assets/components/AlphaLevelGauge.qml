import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.level-gauge"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 70
    readonly property int intrinsicHeight: 120
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "severity", "freshness", "simulation", "online"]
    readonly property var anchors: [
        { name: "port",   x: 0.50, y: 0.00, direction: "top",    purpose: "signal" },
        { name: "mount",  x: 0.50, y: 1.00, direction: "bottom", purpose: "utility" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-level-gauge.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
