pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：渲染设计态水泵状态。这里只展示**设计态示例值**，
// 实时值由运行态 IndustrialPumpRuntime.qml 经 tagManager 绑定，不冒充实时工况。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "水泵"
    property bool running: false
    property bool fault: false
    property var pressure: null
    property var flow: null

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.fault ? HyTokens.stateCritical : HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 3
            Text { text: root.title; color: HyTokens.textPrimary; font.pixelSize: 13; font.bold: true }
            Text {
                text: "压力 " + (root.pressure !== undefined && root.pressure !== null && root.pressure !== ""
                                 ? String(root.pressure) : "--") + " MPa"
                color: HyTokens.textPrimary; font.pixelSize: 12
            }
            Text {
                text: "流量 " + (root.flow !== undefined && root.flow !== null && root.flow !== ""
                                 ? String(root.flow) : "--") + " m³/h"
                color: HyTokens.textPrimary; font.pixelSize: 12
            }
            Text {
                text: "设计态示例 · 未连接实时数据"
                color: HyTokens.textSecondary; font.pixelSize: 10
            }
        }
    }
}
