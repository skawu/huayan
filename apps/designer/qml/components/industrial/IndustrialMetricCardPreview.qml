pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：渲染设计态标题 / 数值 / 单位 / 状态。
// 实时值由运行态 IndustrialMetricCardRuntime.qml 经 tagManager 绑定；
// 这里只展示**设计态示例值**，并在卡片上明确标注，不冒充实时工况数据。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "指标卡"
    property string unit: ""
    property var value: null
    property string status: "normal"

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.status === "alarm" ? HyTokens.stateCritical
                     : (root.status === "warning" ? HyTokens.stateWarning : HyTokens.borderSubtle)

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text {
                text: root.title
                color: HyTokens.textPrimary
                font.pixelSize: 13
                font.bold: true
            }
            Text {
                // 未配置示例值时显示 "--"，不显示 0 冒充读数。
                text: (root.value !== undefined && root.value !== null && root.value !== ""
                       ? String(root.value) : "--") + (root.unit ? " " + root.unit : "")
                color: HyTokens.brandPrimary
                font.pixelSize: 24
                font.bold: true
            }
            Text {
                text: "设计态示例 · " + (root.status === "alarm" ? "告警示例"
                     : (root.status === "warning" ? "预警示例" : "状态示例"))
                color: HyTokens.textSecondary
                font.pixelSize: 10
            }
        }
    }
}
