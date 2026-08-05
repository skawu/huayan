// HySemanticState — 状态合成与叠加，不拥有业务控制逻辑。
// 正交维度：quality / severity / freshness / simulation / online。
// 关键状态必须同时使用颜色以外的文本、图标、形状或标识。
import QtQuick
import QtQuick.Controls
import QtQuick.Shapes 1.0

Item {
    id: root
    implicitWidth: 96
    implicitHeight: 28

    // 正交维度（由 DesignerAssets.composeState 或业务绑定注入）
    property string quality: "good"        // good|uncertain|bad
    property string severity: "none"       // none|warning|critical
    property string freshness: "live"      // live|stale
    property string simulation: "real"     // real|simulated
    property string online: "online"       // online|offline
    property bool showLabel: true
    property int scale: 100                // 100|75|50 三档缩放（影响字号）

    readonly property string colorToken: {
        if (root.online === "offline") return "#6b7280"
        if (root.quality === "bad") return "#ff6b6b"
        if (root.severity === "critical") return "#ff3860"
        if (root.severity === "warning") return "#ffb454"
        if (root.quality === "uncertain") return "#f5d76e"
        if (root.freshness === "stale") return "#9b8cff"
        if (root.simulation === "simulated") return "#4dd0e1"
        return "#36d399"
    }
    readonly property string shapeToken: {
        if (root.online === "offline") return "diamond"
        if (root.quality === "bad") return "x"
        if (root.severity === "critical" || root.severity === "warning") return "triangle"
        if (root.quality === "uncertain") return "question"
        if (root.freshness === "stale") return "clock"
        if (root.simulation === "simulated") return "wave"
        return "circle"
    }
    readonly property string textLabel: {
        var s = root.online === "offline" ? "OFFLINE"
              : root.quality === "bad" ? "BAD"
              : root.quality === "uncertain" ? "UNCERTAIN" : "OK"
        if (root.severity === "critical") s += " / CRIT"
        else if (root.severity === "warning") s += " / WARN"
        if (root.freshness === "stale") s += " / STALE"
        if (root.simulation === "simulated") s += " / SIM"
        return s
    }
    readonly property string iconName: {
        if (root.online === "offline") return "cloud-off"
        if (root.quality === "bad") return "alert-octagon"
        if (root.severity === "critical") return "alert-triangle"
        if (root.severity === "warning") return "alert-triangle"
        if (root.quality === "uncertain") return "help-circle"
        if (root.freshness === "stale") return "clock"
        if (root.simulation === "simulated") return "cpu"
        return "check-circle"
    }

    Row {
        anchors.centerIn: parent
        spacing: 6
        // 形状标识（非颜色提示）
        Shape {
            id: stateShape
            width: Math.round(14 * root.scale / 100)
            height: Math.round(14 * root.scale / 100)
            anchors.verticalCenter: parent.verticalCenter
            ShapePath {
                strokeColor: root.colorToken
                strokeWidth: 2
                fillColor: root.colorToken
                startX: stateShape.width / 2
                startY: 1
                PathArc {
                    x: stateShape.width / 2
                    y: stateShape.height - 1
                    radiusX: stateShape.width / 2 - 1
                    radiusY: stateShape.height / 2 - 1
                }
            }
        }
        Text {
            visible: root.showLabel
            text: root.textLabel
            color: root.colorToken
            font.pixelSize: Math.max(9, Math.round(11 * root.scale / 100))
            font.bold: root.severity !== "none" || root.quality === "bad" || root.online === "offline"
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
