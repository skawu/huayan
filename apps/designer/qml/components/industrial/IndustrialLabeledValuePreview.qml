import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：只展示**设计态示例**，实时值由运行态经 tagManager 绑定。
// 与工业水泵预览一致使用普通 Column（Layout 在资产 Loader 上下文会宽度坍塌）。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "标签数值"
    property string label: ""
    property var value: null
    property string unit: ""
    property string status: "normal"   // normal | warning | alarm
    property bool emphasis: false

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 3
            Text {
                text: (root.label && root.label.length > 0) ? root.label : root.title
                color: HyTokens.textPrimary
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                text: ((root.value !== undefined && root.value !== null && root.value !== "")
                       ? String(root.value) : "--") + (root.unit ? " " + root.unit : "")
                color: HyTokens.brandPrimary
                font.pixelSize: 18
                font.bold: true
            }
            Text {
                text: "设计态示例 · 未连接实时数据"
                color: HyTokens.textSecondary
                font.pixelSize: 10
            }
        }
    }
}
