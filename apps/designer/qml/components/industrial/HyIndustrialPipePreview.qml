pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 设计时预览构件：渲染设计态管道（流向/流量）。实时值由运行态 HyIndustrialPipeRuntime.qml
// 经 tagManager 绑定，不冒充实时工况。属性名对齐资产 bindableProperties。
Item {
    id: root
    property bool offlinePreview: false
    property string title: "管道"
    property bool hasAlarm: false
    readonly property bool observedAlarm: !root.offlinePreview && root.hasAlarm
    property var flowRate: null      // m³/h
    property var pressure: null      // MPa
    property var medium: ""

    readonly property bool hasFlow: !root.offlinePreview && root.flowRate !== undefined && root.flowRate !== null && String(root.flowRate) !== ""
    readonly property bool flowing: root.hasFlow && parseFloat(root.flowRate) > 0
    readonly property color statusColor: root.observedAlarm ? HyTokens.authoredColor("stateCritical")
        : (root.flowing ? HyTokens.authoredColor("stateGood") : HyTokens.authoredColor("textDisabled"))

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.observedAlarm ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("borderSubtle")

        // 设计态示例角标：未连接实时数据时出现，明确区分示例值与真实工况。
        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 4
            // 小卡片上角标与标题行会挤在一起；设计态语义已由文字列明确表达，
            // 故只在非紧凑卡片显示角标。
            visible: !root.hasFlow && root.height >= 120
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.authoredColor("stateWarning"); anchors.verticalCenter: parent.verticalCenter }
            Text { text: root.offlinePreview ? "离线只读" : "设计态示例"; color: HyTokens.authoredColor("textSecondary"); font.pixelSize: 9 }
        }

        // 权威图形：与 Runtime 共用的 HyPipeSegment（Canvas 管体 + 介质色 + 流动圆点动画）。
        // 该组件按 length + 2*pad 自适应且 Canvas 铺满父区域；放进独立图形区，
        // 文字左列保留原有流量/压力/设计态标注，工程语义与绑定词不变。
        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            Item {
                width: Math.max(60, parent.width * 0.5)
                height: parent.height
                clip: true
                Loader {
                    id: pipeGraphic
                    anchors.fill: parent
                    source: "qrc:/apps/common/qml/components/equipment/HyPipeSegment.qml"
                }
            }
            // 设计态给示例介质与流动；流量为 0 或缺失时管段静止，不冒充实时流动。
            Binding { target: pipeGraphic.item; property: "medium"; value: "water"; when: pipeGraphic.status === Loader.Ready }
            Binding { target: pipeGraphic.item; property: "orientation"; value: "horizontal"; when: pipeGraphic.status === Loader.Ready }
            Binding { target: pipeGraphic.item; property: "shape"; value: "straight"; when: pipeGraphic.status === Loader.Ready }
            Binding { target: pipeGraphic.item; property: "isFlowing"; value: root.flowing; when: pipeGraphic.status === Loader.Ready }
            Binding { target: pipeGraphic.item; property: "currentState"; value: root.observedAlarm ? 2 : 0; when: pipeGraphic.status === Loader.Ready }

            Column {
                width: parent.width - Math.max(60, parent.width * 0.5) - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Row {
                    width: parent.width
                    spacing: 6
                    Rectangle { width: 8; height: 8; radius: 4; color: root.statusColor; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: root.title; color: HyTokens.authoredColor("textPrimary"); font.pixelSize: 13; font.bold: true; elide: Text.ElideRight; width: parent.width - 14 }
                }
                Text {
                    text: "流量 " + (root.offlinePreview ? "—" : (root.hasFlow ? root.flowRate : "示例 48.2")) + " m³/h"
                    color: root.hasFlow ? HyTokens.authoredColor("textPrimary") : HyTokens.authoredColor("textDisabled")
                    font.pixelSize: 11
                }
                Text {
                    text: root.offlinePreview ? "压力 — · 无观测数据" : (root.pressure !== undefined && root.pressure !== null && String(root.pressure) !== "")
                        ? ("压力 " + root.pressure + " MPa")
                        : "未连接实时数据（设计态示例）"
                    color: HyTokens.authoredColor("textSecondary")
                    font.pixelSize: 9
                    elide: Text.ElideRight
                    width: parent.width
                }
            }
        }
    }
}
