import QtQuick

Item {
    id: root
    readonly property string assetId: "alpha.pipe-h"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 160
    readonly property int intrinsicHeight: 24
    readonly property bool transparentBackground: true
    readonly property var supportedStateDimensions: ["quality", "freshness", "online"]
    readonly property var anchors: [
        { name: "inlet",  x: 0.00, y: 0.50, direction: "left",  purpose: "process" },
        { name: "outlet", x: 1.00, y: 0.50, direction: "right", purpose: "process" }
    ]
    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight
    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pipe-h.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
