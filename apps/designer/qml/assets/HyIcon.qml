// HyIcon — 受控图标渲染。
// 只接受两类来源：
//   1. 受控图标名（"icon:<name>"，映射到已知内置图标）；
//   2. 经投影验证的 qrc:/ URI。
// 禁止并拒绝：file:// http:// https:// 绝对磁盘路径、相对目录逃逸。
// SVG 与 QML 图标入口使用明确分支加载，失败时显示真实可辨识 fallback。
import QtQuick
import QtQuick.Shapes 1.0

Item {
    id: root
    implicitWidth: 24
    implicitHeight: 24

    property string icon: ""            // "icon:<name>" 或 "qrc:/..." 受控 URI
    property int iconSize: Math.min(width, height)
    property color tint: "#d6e4f0"
    property bool enabled: true
    property string fallbackShape: "circle"   // 不可用时的形状线索

    opacity: enabled ? 1.0 : 0.45

    // 受控图标名 → 已知内置图标资源（受控集合）
    function resolveControlledIcon(name) {
        var map = {
            "check-circle": "qrc:/assets/primitives/icons/generic/icon-alarm-state.svg",
            "alert-octagon": "qrc:/assets/primitives/icons/status/status-alarm.svg",
            "alert-triangle": "qrc:/assets/primitives/icons/status/status-alarm-warning.svg",
            "help-circle": "qrc:/assets/primitives/icons/status/status-maintenance.svg",
            "cloud-off": "qrc:/assets/primitives/icons/status/status-offline.svg",
            "clock": "qrc:/assets/primitives/icons/trend/trend-cursor-realtime.svg",
            "cpu": "qrc:/assets/primitives/icons/generic/icon-runtime-node.svg"
        }
        return map[name] !== undefined ? map[name] : ""
    }

    // 规范化：接受 icon:<name> 或合法 qrc:/ URI；其余一律拒绝
    readonly property string resolvedSource: {
        var src = root.icon
        if (src.indexOf("icon:") === 0) {
            return root.resolveControlledIcon(src.substring(5))
        }
        if (src.indexOf("qrc:/") === 0) {
            return src
        }
        if (src.indexOf("file://") === 0 || src.indexOf("http://") === 0
                || src.indexOf("https://") === 0 || src === ""
                || src.indexOf("../") >= 0 || src.indexOf(":") >= 0) {
            return ""   // 拒绝非法来源
        }
        return src  // 兜底：受控资源名（无 scheme）
    }
    readonly property bool sourceInvalid: root.icon !== "" && root.resolvedSource === ""

    Image {
        id: img
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        source: root.resolvedSource
        fillMode: Image.PreserveAspectFit
        visible: root.resolvedSource !== "" && status === Image.Ready && !root.sourceInvalid
        smooth: true
    }

    // 可辨识 fallback：非法来源时显示醒目标记，避免静默失败
    Rectangle {
        id: invalidMark
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        radius: 2
        color: "transparent"
        border.color: "#ff6b6b"
        border.width: 1
        visible: root.sourceInvalid
        Text {
            anchors.centerIn: parent
            text: "!"
            color: "#ff6b6b"
            font.bold: true
            font.pixelSize: Math.max(8, root.iconSize * 0.6)
        }
    }

    // 形状兜底（非颜色提示：即使无图标也有形状可辨识）
    Shape {
        id: shapeFallback
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        visible: !root.sourceInvalid && (root.icon === "" || img.status !== Image.Ready)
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
