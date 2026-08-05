// HyIcon — 只处理产品和操作图标，优先 SVG。
// 设计边界（AT-03）：纯展示，不持有资产数据、不读磁盘、不解析 JSON。
import QtQuick
import QtQuick.Shapes 1.0

Item {
    id: root
    implicitWidth: 24
    implicitHeight: 24

    // icon: 图标名或 "qrc:/..." / "file://..." 路径
    property string icon: ""
    property int iconSize: Math.min(width, height)
    property color tint: "#d6e4f0"
    property bool enabled: true
    property string fallbackShape: "circle"   // 当图标不可用时给出形状线索

    opacity: enabled ? 1.0 : 0.45

    // 优先 SVG / 图片源
    Image {
        id: img
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        source: root.icon
        fillMode: Image.PreserveAspectFit
        visible: root.icon !== "" && status === Image.Ready
        smooth: true
    }

    // 形状兜底（非颜色提示：即使无图标也有形状可辨识）
    Shape {
        id: shapeFallback
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        visible: root.icon === "" || img.status !== Image.Ready
        ShapePath {
            strokeColor: root.tint
            strokeWidth: 2
            fillColor: "transparent"
            startX: root.iconSize / 2; startY: 2
            PathArc {
                x: root.iconSize / 2; y: root.iconSize - 2
                radiusX: root.iconSize / 2 - 2; radiusY: root.iconSize / 2 - 2
            }
        }
    }
}
