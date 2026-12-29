pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// 设计时预览构件：渲染设计态储罐液位。此处只展示**设计态示例值**，
// 实时值由运行态 HyIndustrialTankRuntime.qml 经 tagManager 绑定，不冒充实时工况。
// 属性名对齐规范词汇（bindableProperties），与运行态共用一套，消除设计/运行词汇分叉。
Item {
    id: root
    property bool offlinePreview: false
    property string tagFreshness: ""
    property string tagConnectivity: ""
    property string title: "储罐"
    property string medium: ""
    property var hasAlarm: undefined
    property var level: null          // 液位百分比 0~100
    property var temperature: null    // ℃
    property var capacity: null       // m³

    // 合法 0% 与缺失必须区分；NaN/越界视为缺失，不钳制成正常值。
    readonly property bool hasLevel: !root.offlinePreview && root.tagFreshness !== "never-observed" && StatusSemantics.percent(root.level)
    readonly property bool hasCapacity: StatusSemantics.finiteNumber(root.capacity)
    readonly property bool hasTemperature: !root.offlinePreview && root.tagFreshness !== "never-observed" && StatusSemantics.finiteNumber(root.temperature)
    readonly property real levelPct: root.hasLevel ? root.level : 0
    readonly property bool neverObserved: root.offlinePreview || (!root.hasLevel && !root.hasTemperature)
    readonly property var presentation: root.offlinePreview ? StatusSemantics.sample(undefined, "never-observed", 2, "unknown", false)
        : root.tagFreshness === "stale" || root.tagFreshness === "never-observed"
            ? StatusSemantics.sample(undefined, root.tagFreshness, 2, root.tagConnectivity, false)
            : StatusSemantics.device("tank", root.level, root.hasAlarm, undefined, undefined)
    readonly property string statusText: root.presentation.text
    readonly property color statusColor: root.presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical")
      : root.presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning") : root.presentation.tone === "good" ? HyTokens.authoredColor("stateGood")
      : root.hasLevel ? HyTokens.authoredColor("textSecondary") : HyTokens.authoredColor("textDisabled")

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("borderSubtle")

        // 设计态示例角标：未连接实时数据时出现，明确区分示例值与真实工况。
        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 4
            visible: true
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.authoredColor("textDisabled"); anchors.verticalCenter: parent.verticalCenter }
            Text { text: root.neverObserved ? "未接入 / 无数据" : "设计/模拟 · 非现场"; color: HyTokens.authoredColor("textSecondary"); font.pixelSize: 9 }
        }

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            // 工艺本体：中性储罐 SVG，不带固定液位或运行色；液位/状态在右侧表现层。
            Item {
                id: tankGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.44, parent.height * 1.625))
                height: width / 1.625
                anchors.verticalCenter: parent.verticalCenter
                clip: true
                Image {
                    id: tankGraphic
                    width: 260
                    height: 160
                    anchors.centerIn: parent
                    scale: Math.min(tankGraphicBox.width / 260, tankGraphicBox.height / 160)
                    transformOrigin: Item.Center
                    source: "qrc:/assets/primitives/devices/fluid/device-tank-neutral.svg"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
            }

            Column {
                width: parent.width - tankGraphicBox.width - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Row {
                    width: parent.width
                    spacing: 6
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        color: root.statusColor
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: root.title
                        color: HyTokens.authoredColor("textPrimary")
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                        width: parent.width - 14
                    }
                }
                Text {
                    text: root.hasLevel ? ("液位 " + String(root.level) + " %") : "液位 —"
                    color: root.hasLevel ? HyTokens.authoredColor("textPrimary") : HyTokens.authoredColor("textDisabled")
                    font.pixelSize: 12
                }
                Text {
                    text: (root.medium.length > 0 ? root.medium + " · " : "") + (root.hasCapacity ? ("容积 " + root.capacity + " m³") : "容积未设置")
                    width: parent.width
                    elide: Text.ElideRight
                    color: HyTokens.authoredColor("textSecondary")
                    font.pixelSize: 10
                }
                Text {
                    objectName: "tankStatusText"
                    text: (root.hasTemperature ? "温度 " + root.temperature + " ℃ · " : "") + root.statusText
                    color: HyTokens.authoredColor("textSecondary")
                    font.pixelSize: 10
                    elide: Text.ElideRight
                    width: parent.width
                }
            }
        }
    }
}
