import QtQuick

// AT-03 Alpha 工业泵 QML 组件（designerEntryUri 正式入口）。
// SVG 仅作为本组件内部资源；锚点为归一化结构化对象。
Item {
    id: root

    // 只读资产元数据（来自 DesignerAssets 投影，QML 侧仅消费）
    readonly property string assetId: "alpha.pump"
    readonly property string assetVersion: "1.0.0"
    readonly property int intrinsicWidth: 140
    readonly property int intrinsicHeight: 90
    readonly property bool transparentBackground: true

    // 受控状态维度（正交，非颜色单一提示）
    readonly property var supportedStateDimensions: [
        "quality", "severity", "freshness", "simulation", "online"
    ]

    // 结构化锚点：归一化坐标 + 方向 + 用途
    readonly property var anchors: [
        { name: "inlet",  x: 0.00, y: 0.55, direction: "left",  purpose: "process" },
        { name: "outlet", x: 1.00, y: 0.55, direction: "right", purpose: "process" },
        { name: "mount",  x: 0.50, y: 0.95, direction: "bottom", purpose: "power" }
    ]

    implicitWidth: intrinsicWidth
    implicitHeight: intrinsicHeight

    Image {
        anchors.fill: parent
        source: "qrc:/assets/primitives/industrial-assets/components/svg/alpha-pump.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        sourceSize: Qt.size(intrinsicWidth, intrinsicHeight)
    }
}
