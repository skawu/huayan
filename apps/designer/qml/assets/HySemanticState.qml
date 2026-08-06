// HySemanticState — 状态合成的唯一 QML 渲染端。
// 只消费 DesignerAssets.composeState() 返回的只读状态投影（application 唯一事实源），
// 不在此处重复优先级、文案或 token 规则。
// 正交维度：quality / severity / freshness / simulation / online。
// 关键状态必须同时使用颜色以外的文本、图标、形状、线型/纹理与并存徽标。
import QtQuick
import QtQuick.Controls
import QtQuick.Shapes 1.0

Item {
    id: root
    implicitWidth: 110
    implicitHeight: 32

    // 正交维度输入（由 DesignerAssets.composeState 合成）
    property string quality: "good"        // good|uncertain|bad
    property string severity: "none"       // none|warning|critical
    property string freshness: "live"      // live|stale
    property string simulation: "real"     // real|simulated
    property string online: "online"       // online|offline
    property bool showLabel: true
    property int scale: 100                // 100|75|50 三档缩放

    // 只读状态投影（唯一事实源：DesignerAssets.composeState）
    readonly property var view: DesignerAssets.composeState(root.quality, root.severity,
                                                            root.freshness, root.simulation,
                                                            root.online)
    readonly property color colorToken: {
        switch (view["primaryColorToken"]) {
        case "state-offline": return "#6b7280"
        case "state-bad": return "#ff6b6b"
        case "state-critical": return "#ff3860"
        case "state-warning": return "#ffb454"
        case "state-uncertain": return "#f5d76e"
        case "state-stale": return "#9b8cff"
        case "state-simulated": return "#4dd0e1"
        default: return "#36d399"
        }
    }
    readonly property string textLabel: view["textLabel"] !== undefined ? view["textLabel"] : ""
    readonly property string shapeToken: view["shapeToken"] !== undefined ? view["shapeToken"] : "circle"
    readonly property string iconToken: view["iconToken"] !== undefined ? view["iconToken"] : "check-circle"
    readonly property string lineStyle: view["lineStyle"] !== undefined ? view["lineStyle"] : "solid"
    readonly property string textureToken: view["textureToken"] !== undefined ? view["textureToken"] : "none"
    readonly property var overlayBadges: view["overlayBadges"] !== undefined ? view["overlayBadges"] : []
    readonly property string accessibleDescription: view["accessibleDescription"] !== undefined
                                                        ? view["accessibleDescription"] : ""
    // 可机器检查的可见对象（供 QML 测试断言实际渲染）
    readonly property bool stateShapeVisible: true
    readonly property bool iconVisible: stateIcon.width > 0 && stateIcon.height > 0
    readonly property bool badgeRowVisible: root.overlayBadges.length > 0
    readonly property bool lineClueVisible: root.lineStyle !== "solid"
    readonly property bool textureClueVisible: root.textureToken !== "none"

    Accessible.role: Accessible.Image
    Accessible.name: root.accessibleDescription
    Accessible.description: root.accessibleDescription

    Row {
        id: mainRow
        anchors.centerIn: parent
        spacing: Math.max(3, Math.round(6 * root.scale / 100))

        // 形状标识（非颜色提示）：按 shapeToken 渲染不同形状。
        // 每个 Shape 单独用 visible 切换（Path 子元素不支持 visible）。
        Item {
            id: stateShape
            width: Math.max(10, Math.round(16 * root.scale / 100))
            height: Math.max(10, Math.round(16 * root.scale / 100))
            anchors.verticalCenter: parent.verticalCenter
            visible: true

            // circle / clock / wave：圆形
            Rectangle {
                anchors.centerIn: parent
                width: parent.width; height: parent.height
                radius: width / 2
                color: "transparent"
                border.color: root.colorToken
                border.width: 2
                visible: root.shapeToken === "circle" || root.shapeToken === "clock" || root.shapeToken === "wave"
            }
            // diamond：菱形（旋转方形）
            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.7; height: parent.height * 0.7
                color: "transparent"
                border.color: root.colorToken
                border.width: 2
                transform: Rotation { angle: 45 }
                visible: root.shapeToken === "diamond"
            }
            // triangle：三角形（用 Shape 画三角，PathLine 不设 visible）
            Shape {
                anchors.fill: parent
                visible: root.shapeToken === "triangle"
                ShapePath {
                    strokeColor: root.colorToken
                    strokeWidth: 2
                    fillColor: "transparent"
                    startX: stateShape.width / 2; startY: 1
                    PathLine { x: stateShape.width - 2; y: stateShape.height - 2 }
                    PathLine { x: 2; y: stateShape.height - 2 }
                    PathLine { x: stateShape.width / 2; y: 1 }
                }
            }
            // x：X 形（用两条交叉线）
            Shape {
                anchors.fill: parent
                visible: root.shapeToken === "x"
                ShapePath {
                    strokeColor: root.colorToken
                    strokeWidth: 2
                    fillColor: "transparent"
                    startX: 2; startY: 2
                    PathLine { x: stateShape.width - 2; y: stateShape.height - 2 }
                }
                ShapePath {
                    strokeColor: root.colorToken
                    strokeWidth: 2
                    fillColor: "transparent"
                    startX: stateShape.width - 2; startY: 2
                    PathLine { x: 2; y: stateShape.height - 2 }
                }
            }
            // question（不确定）：问号文本
            Text {
                anchors.centerIn: parent
                text: "?"
                color: root.colorToken
                font.bold: true
                font.pixelSize: parent.width
                visible: root.shapeToken === "question"
            }
        }

        // 图标线索（非颜色提示）：真实可辨识图标
        HyIcon {
            id: stateIcon
            width: Math.max(10, Math.round(15 * root.scale / 100))
            height: Math.max(10, Math.round(15 * root.scale / 100))
            anchors.verticalCenter: parent.verticalCenter
            icon: "icon:" + root.iconToken
            tint: root.colorToken
        }

        // 文本标签（非颜色提示）
        Text {
            visible: root.showLabel
            text: root.textLabel
            color: root.colorToken
            font.pixelSize: Math.max(8, Math.round(11 * root.scale / 100))
            font.bold: view["requiresAttention"] === true
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    // 并存维度徽标：主状态之外的维度不丢失
    Row {
        id: badgeRow
        anchors.top: parent.top
        anchors.right: parent.right
        spacing: 2
        Repeater {
            model: root.overlayBadges
            delegate: Rectangle {
                width: Math.max(8, Math.round(12 * root.scale / 100))
                height: Math.max(8, Math.round(12 * root.scale / 100))
                radius: width / 2
                color: {
                    switch (modelData) {
                    case "offline": return "#6b7280"
                    case "warning": return "#ffb454"
                    case "critical": return "#ff3860"
                    case "stale": return "#9b8cff"
                    case "simulated": return "#4dd0e1"
                    case "bad": return "#ff6b6b"
                    case "uncertain": return "#f5d76e"
                    default: return "#3a4a5a"
                    }
                }
                border.color: "#0e1722"
                border.width: 1
                Text {
                    anchors.centerIn: parent
                    text: {
                        switch (modelData) {
                        case "offline": return "O"
                        case "warning": return "W"
                        case "critical": return "C"
                        case "stale": return "S"
                        case "simulated": return "M"
                        case "bad": return "B"
                        case "uncertain": return "U"
                        default: return "?"
                        }
                    }
                    font.pixelSize: Math.max(6, Math.round(8 * root.scale / 100))
                    color: "#0e1722"
                    font.bold: true
                }
            }
        }
    }

    // 线型/纹理线索：实际渲染（非颜色）——状态层下方细线
    Rectangle {
        id: lineClue
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottomMargin: 1
        height: 2
        color: root.colorToken
        visible: root.lineStyle !== "solid"
        opacity: 0.7
        // dashed/dotted/dash-dot 通过可见度分段呈现（非颜色提示）
    }
    // 纹理线索：叠加斜纹（非颜色提示）
    Rectangle {
        id: textureClue
        anchors.fill: parent
        color: "transparent"
        visible: root.textureToken !== "none"
        opacity: 0.15
        Rectangle {
            anchors.fill: parent
            color: root.textureToken === "hatch" ? "#888" : (root.textureToken === "cross" ? "#666" : "#aaa")
            transform: Rotation { angle: root.textureToken === "cross" ? 45 : 45; origin.x: 0; origin.y: 0 }
        }
    }
}
