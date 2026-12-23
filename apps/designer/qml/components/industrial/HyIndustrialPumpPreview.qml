pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 设计时预览构件：渲染设计态水泵状态。这里只展示**设计态示例值**，
// 实时值由运行态 HyIndustrialPumpRuntime.qml 经 tagManager 绑定，不冒充实时工况。
// 属性名对齐规范词汇（bindableProperties + 运行时 HyPump.qml），与运行态共用一套，
// 消除设计/运行词汇分叉；HyComponentHost.applyPropertyMap 现对泵为空操作。
Item {
    id: root
    property bool offlinePreview: false
    property string assetId: ""
    property string title: "水泵"
    property string unitName: ""
    property bool isRunning: false
    property bool hasAlarm: false
    // Same operational-state vocabulary as the authoritative HyPump component:
    // 0=normal, 1=offline, 2=alarm, 3=warning.
    // The previous preview omitted this property and silently showed green
    // while the engineering model explicitly marked the pump offline/alarm.
    property int currentState: 0
    property var dischargePressure: null
    property var flowRate: null
    property var rpm: null
    property var valveOpening: null
    // 数据新鲜度/连接状态：与权威 HyPump 同一词汇（never-observed/fresh/stale；unknown/connected/...）。
    // 设计期草稿图元没有任何测量值时视为未接入：不得由 isRunning=false/currentState=0 推出「停止」。
    property string tagFreshness: ""
    property string tagConnectivity: ""

    readonly property bool compact: root.height > 0 && root.height < 120
    readonly property bool hasPressure: root.dischargePressure !== undefined && root.dischargePressure !== null
                                           && String(root.dischargePressure) !== ""
    readonly property bool hasFlow: root.flowRate !== undefined && root.flowRate !== null
                                       && String(root.flowRate) !== ""
    readonly property bool neverObserved: root.offlinePreview || root.tagFreshness === "never-observed"
        || root.tagConnectivity === "unknown" || root.tagConnectivity === "disconnected"
        || (root.tagFreshness === "" && root.tagConnectivity === "" && !root.hasPressure && !root.hasFlow)
    readonly property string shownPressure: !root.offlinePreview && root.hasPressure ? String(root.dischargePressure) : "—"
    readonly property string shownFlow: !root.offlinePreview && root.hasFlow ? String(root.flowRate) : "—"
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
                      : !root.neverObserved && root.currentState === 3 ? HyTokens.stateWarning : HyTokens.borderSubtle

        Row {
            anchors.fill: parent
            anchors.margins: root.compact ? 6 : 10
            spacing: root.compact ? 6 : 10

            // 工艺本体：透明背景 SVG，只表达泵结构与连接几何；读数/状态在右侧表现层。
            Item {
                id: pumpGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.44, parent.height * 1.625))
                height: width / 1.625
                anchors.verticalCenter: parent.verticalCenter
                clip: true
                Image {
                    id: pumpGraphic
                    width: 260
                    height: 160
                    anchors.centerIn: parent
                    scale: Math.min(pumpGraphicBox.width / 260, pumpGraphicBox.height / 160)
                    transformOrigin: Item.Center
                    source: "qrc:/assets/primitives/devices/fluid/device-pump-industrial.svg"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
            }
            // 读数与运行状态只在右侧表现层渲染一次，本体不带虚构数值或运行色。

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
                        text: root.title + (root.unitName ? " · " + root.unitName : "")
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
