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

    readonly property bool compact: root.height > 0 && root.height < 120
    readonly property bool hasPressure: root.pressure !== undefined && root.pressure !== null
                                           && String(root.pressure) !== ""
    readonly property bool hasFlow: root.flow !== undefined && root.flow !== null
                                       && String(root.flow) !== ""
    readonly property string shownPressure: root.hasPressure ? String(root.pressure) : "1.28"
    readonly property string shownFlow: root.hasFlow ? String(root.flow) : "86.5"
    readonly property color statusColor: root.fault ? HyTokens.stateCritical
        : (root.running ? HyTokens.stateGood : HyTokens.textDisabled)

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.fault ? HyTokens.stateCritical : HyTokens.borderSubtle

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
                text: (root.running ? "运行" : "停止") + (root.fault ? " · 故障" : "")
                color: root.fault ? HyTokens.stateCritical : HyTokens.textSecondary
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
