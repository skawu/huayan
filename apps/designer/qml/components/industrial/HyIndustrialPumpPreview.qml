pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "../../../../common/qml/theme" as SharedTokens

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

    readonly property bool compact: root.height > 0 && root.height < 120
    readonly property bool hasPressure: root.dischargePressure !== undefined && root.dischargePressure !== null
                                           && String(root.dischargePressure) !== ""
    readonly property bool hasFlow: root.flowRate !== undefined && root.flowRate !== null
                                       && String(root.flowRate) !== ""
    readonly property string shownPressure: root.hasPressure ? String(root.dischargePressure) : "1.28"
    readonly property string shownFlow: root.hasFlow ? String(root.flowRate) : "86.5"
    readonly property bool faulted: root.hasAlarm || root.currentState === 2
    readonly property color statusColor: root.faulted ? HyTokens.stateCritical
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

        Column {
            anchors.fill: parent
            anchors.margins: root.compact ? 8 : 12
            spacing: root.compact ? 2 : 4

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
                font.pixelSize: root.compact ? 11 : 12
            }
            Text {
                text: "流量 " + root.shownFlow + " m³/h"
                color: HyTokens.textPrimary
                font.pixelSize: root.compact ? 11 : 12
            }
            Text {
                text: (root.currentState === 1 ? "离线" : (root.isRunning ? "运行" : "停止"))
                      + (root.faulted ? " · 故障"
                         : root.currentState === 3 ? " · 预警" : "")
                color: root.faulted ? HyTokens.stateCritical
                       : root.currentState === 3 ? HyTokens.stateWarning : HyTokens.textSecondary
                font.pixelSize: root.compact ? 10 : 11
            }

            Text {
                visible: !root.compact
                text: (root.hasPressure || root.hasFlow ? "已绑定值" : "设计态示例") + " · 未连接实时数据"
                color: HyTokens.textSecondary
                font.pixelSize: 10
            }
        }
    }
}
