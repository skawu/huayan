pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 设计态预览：只展示**设计态示例值**，实时值由运行态经 tagManager 绑定。
// 结构与 HyIndustrialPumpPreview 一致（Column + Text），避免 Layout 在资产 Loader
// 上下文里宽度坍塌导致整卡空白。
Item {
    id: root
    property bool offlinePreview: false
    property string assetId: ""
    property string title: "标签数值"
    property string label: ""
    property var value: null
    property string unit: ""
    property bool emphasis: false
    property string status: "normal"

    readonly property bool compact: root.height > 0 && root.height < 120
    readonly property bool hasValue: root.value !== undefined && root.value !== null
                                         && String(root.value) !== ""
    readonly property string designSample: {
        const u = String(root.unit || "")
        if (u.indexOf("MPa") >= 0) return "1.28"
        if ((u.indexOf("m") >= 0) && (u.indexOf("3/h") >= 0 || u.indexOf("³/h") >= 0)) return "86.5"
        if (u.indexOf("℃") >= 0 || u.indexOf("°C") >= 0) return "62.5"
        if (u.indexOf("%") >= 0) return "78.0"
        return "0.00"
    }
    readonly property string shownValue: root.offlinePreview ? "—" : (root.hasValue ? String(root.value) : root.designSample)
    readonly property color statusColor: root.offlinePreview ? HyTokens.authoredColor("textDisabled")
        : root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
        : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("stateGood"))

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.offlinePreview ? HyTokens.authoredColor("borderSubtle")
                     : root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
                     : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("borderSubtle"))

        Column {
            anchors.fill: parent
            anchors.margins: root.compact ? 8 : 12
            spacing: root.compact ? 3 : 6

            Row {
                width: parent.width
                spacing: 6
                Rectangle {
                    width: root.compact ? 6 : 8
                    height: root.compact ? 6 : 8
                    radius: width / 2
                    color: root.statusColor
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: root.compact ? 11 : 13
                    font.bold: true
                    elide: Text.ElideRight
                    width: parent.width - 14
                }
            }

            Text {
                text: root.shownValue + (root.unit ? " " + root.unit : "")
                color: HyTokens.authoredColor("brandPrimary")
                font.pixelSize: (root.compact ? 18 : 20) + (root.emphasis ? 2 : 0)
                font.bold: true
            }

            Text {
                visible: !root.compact
                text: root.offlinePreview ? "离线只读 · 无观测数据"
                    : (root.hasValue ? "设计配置值" : "设计态示例") + " · 未连接实时数据"
                color: HyTokens.authoredColor("textSecondary")
                font.pixelSize: 10
            }
        }
    }
}
