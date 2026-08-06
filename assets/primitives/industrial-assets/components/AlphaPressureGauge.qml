import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.pressure-gauge"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 90
    readonly property int intrinsicHeight: 90
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "severity", "freshness", "simulation", "online"]
    readonly property var anchors: [
        { name: "port",  x: 0.00, y: 0.80, direction: "left",  purpose: "process" },
        { name: "mount", x: 0.50, y: 1.00, direction: "bottom", purpose: "utility" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pressure-gauge.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
