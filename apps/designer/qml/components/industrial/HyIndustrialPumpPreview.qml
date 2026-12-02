pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：渲染设计态水泵状态。这里只展示**设计态示例值**，
// 实时值由运行态 HyIndustrialPumpRuntime.qml 经 tagManager 绑定，不冒充实时工况。
// 属性名对齐规范词汇（bindableProperties + 运行时 HyPump.qml），与运行态共用一套，
// 消除设计/运行词汇分叉；HyComponentHost.applyPropertyMap 现对泵为空操作。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "水泵"
    property bool isRunning: false
    property bool hasAlarm: false
    // Same operational-state vocabulary as the authoritative HyPump component:
    // 0=normal, 1=offline, 2=alarm, 3=warning.
    // The previous preview omitted this property and silently showed green
    // while the engineering model explicitly marked the pump offline/alarm.
    property int currentState: 0
    property var dischargePressure: null
    property var flowRate: null
    // 数据新鲜度/连接状态：与权威 HyPump 同一词汇（never-observed/fresh/stale；unknown/connected/...）。
    // 设计期草稿图元没有任何测量值时视为未接入：不得由 isRunning=false/currentState=0 推出「停止」。
    property string tagFreshness: ""
    property string tagConnectivity: ""

    readonly property bool compact: root.height > 0 && root.height < 120
    readonly property bool hasPressure: root.dischargePressure !== undefined && root.dischargePressure !== null
                                           && String(root.dischargePressure) !== ""
    readonly property bool hasFlow: root.flowRate !== undefined && root.flowRate !== null
                                       && String(root.flowRate) !== ""
    readonly property bool neverObserved: root.tagFreshness === "never-observed"
        || root.tagConnectivity === "unknown" || root.tagConnectivity === "disconnected"
        || (root.tagFreshness === "" && root.tagConnectivity === "" && !root.hasPressure && !root.hasFlow)
    readonly property string shownPressure: root.hasPressure ? String(root.dischargePressure) : "—"
    readonly property string shownFlow: root.hasFlow ? String(root.flowRate) : "—"
    readonly property bool faulted: !root.neverObserved && (root.hasAlarm || root.currentState === 2)
    readonly property color statusColor: root.neverObserved ? HyTokens.textDisabled
        : root.faulted ? HyTokens.stateCritical
        : root.currentState === 3 ? HyTokens.stateWarning
        : root.currentState === 1 ? HyTokens.textDisabled
        : (root.isRunning ? HyTokens.stateGood : HyTokens.textDisabled)

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.faulted ? HyTokens.stateCritical
                      : root.currentState === 3 ? HyTokens.stateWarning : HyTokens.borderSubtle

        Row {
            anchors.fill: parent
            anchors.margins: root.compact ? 6 : 10
            spacing: root.compact ? 6 : 10

            // 权威图形：与 Runtime 共用的 HyPump（P&ID 泵体 + 进出口管道 + 状态着色 + 旋转叶轮）。
            // 该组件按 1:1 设计，必须放进正方形区，否则圆角背景与角标会被横向拉伸。
            Item {
                id: pumpGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.44, parent.height))
                height: width
                anchors.verticalCenter: parent.verticalCenter
                clip: true
                // HyPump 按 120×120 设计并自带四角读数：用原生尺寸居中再等比缩放，
                // 既不被拉伸成椭圆，也不会裁掉角标。
                Loader {
                    id: pumpGraphic
                    width: 120
                    height: 120
                    anchors.centerIn: parent
                    scale: pumpGraphicBox.width / 120
                    transformOrigin: Item.Center
                    source: "qrc:/apps/common/qml/components/equipment/HyPump.qml"
                }
            }
            // 数值只在右侧文本区渲染一次；关闭 HyPump 自带四角读数，避免 1.3 与 1.28 并存。
            Binding { target: pumpGraphic.item; property: "showReadings"; value: false; when: pumpGraphic.status === Loader.Ready }
            Binding { target: pumpGraphic.item; property: "dischargePressure"; value: Number(root.dischargePressure) || 0; when: pumpGraphic.status === Loader.Ready }
            Binding { target: pumpGraphic.item; property: "flowRate"; value: Number(root.flowRate) || 0; when: pumpGraphic.status === Loader.Ready }
            Binding { target: pumpGraphic.item; property: "isRunning"; value: root.isRunning && !root.neverObserved; when: pumpGraphic.status === Loader.Ready }
            Binding { target: pumpGraphic.item; property: "hasAlarm"; value: root.faulted; when: pumpGraphic.status === Loader.Ready }
            Binding { target: pumpGraphic.item; property: "currentState"; value: root.neverObserved ? 1 : root.currentState; when: pumpGraphic.status === Loader.Ready }

            Column {
                width: parent.width - pumpGraphicBox.width - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                spacing: root.compact ? 2 : 3

                Row {
                    width: parent.width
                    spacing: 6
                    Rectangle {
                        width: root.compact ? 6 : 8
                        height: width
                        radius: width / 2
                        color: root.statusColor
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: root.title
                        color: HyTokens.textPrimary
                        font.pixelSize: root.compact ? 11 : 13
                        font.bold: true
                        elide: Text.ElideRight
                        width: parent.width - 14
                    }
                }
                Text {
                    text: "压力 " + root.shownPressure + " MPa"
                    color: HyTokens.textPrimary
                    font.pixelSize: root.compact ? 10 : 12
                }
                Text {
                    text: "流量 " + root.shownFlow + " m³/h"
                    color: HyTokens.textPrimary
                    font.pixelSize: root.compact ? 10 : 12
                }
                Text {
                    text: root.neverObserved ? "未接入 · 无数据"
                          : (root.currentState === 1 ? "离线" : (root.isRunning ? "运行" : "停止"))
                            + (root.faulted ? " · 故障"
                               : root.currentState === 3 ? " · 预警" : "")
                    color: root.neverObserved ? HyTokens.textDisabled
                           : root.faulted ? HyTokens.stateCritical
                           : root.currentState === 3 ? HyTokens.stateWarning : HyTokens.textSecondary
                    font.pixelSize: root.compact ? 9 : 11
                }
                Text {
                    visible: !root.compact
                    text: root.neverObserved ? "设计期草稿 · 未接入采集"
                          : (root.hasPressure || root.hasFlow ? "已绑定值" : "设计态示例") + " · 未连接实时数据"
                    color: HyTokens.textSecondary
                    font.pixelSize: 9
                    elide: Text.ElideRight
                    width: parent.width
                }
            }
        }
    }
}
