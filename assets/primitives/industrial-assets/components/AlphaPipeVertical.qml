import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.pipe-v"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 24
    readonly property int intrinsicHeight: 160
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "freshness", "online"]
    readonly property var anchors: [
        { name: "inlet",  x: 0.50, y: 0.00, direction: "top",    purpose: "process" },
        { name: "outlet", x: 0.50, y: 1.00, direction: "bottom", purpose: "process" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pipe-v.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
