pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 设计时预览构件：渲染设计态管道（流向/流量）。实时值由运行态 HyIndustrialPipeRuntime.qml
// 经 tagManager 绑定，不冒充实时工况。属性名对齐资产 bindableProperties。
Item {
    id: root
    property string title: "管道"
    property bool hasAlarm: false
    property var flowRate: null      // m³/h
    property var pressure: null      // MPa
    property var medium: ""

    readonly property bool hasFlow: root.flowRate !== undefined && root.flowRate !== null && String(root.flowRate) !== ""
    readonly property bool flowing: root.hasFlow && parseFloat(root.flowRate) > 0
    readonly property color statusColor: root.hasAlarm ? HyTokens.stateCritical
        : (root.flowing ? HyTokens.stateGood : HyTokens.textDisabled)

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.hasAlarm ? HyTokens.stateCritical : HyTokens.borderSubtle

        // 设计态示例角标：未连接实时数据时出现，明确区分示例值与真实工况。
        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 4
            visible: !root.hasFlow
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.stateWarning; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "设计态示例"; color: HyTokens.textSecondary; font.pixelSize: 9 }
        }

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Row {
                width: parent.width
                spacing: 6
                Rectangle { width: 8; height: 8; radius: 4; color: root.statusColor; anchors.verticalCenter: parent.verticalCenter }
                Text { text: root.title; color: HyTokens.textPrimary; font.pixelSize: 13; font.bold: true; elide: Text.ElideRight; width: parent.width - 14 }
            }
            // 管道示意：水平管段 + 流动箭头
            Item {
                width: parent.width
                height: Math.max(40, parent.height - 70)
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 4
                    width: parent.width - 8
                    height: 14
                    radius: 7
                    color: root.statusColor
                    opacity: 0.35
                }
                Text {
                    anchors.centerIn: parent
                    text: root.flowing ? "▶ 流动" : "■ 静止"
                    color: HyTokens.textPrimary
                    font.pixelSize: 13
                    font.bold: true
                }
            }
            Text {
                text: "流量 " + (root.hasFlow ? root.flowRate : "示例 48.2") + " m³/h"
                color: root.hasFlow ? HyTokens.textPrimary : HyTokens.textDisabled
                font.pixelSize: 12
            }
            Text {
                text: (root.pressure !== undefined && root.pressure !== null && String(root.pressure) !== "")
                    ? ("压力 " + root.pressure + " MPa")
                    : "未连接实时数据（设计态示例）"
                color: HyTokens.textSecondary
                font.pixelSize: 10
            }
        }
    }
}
