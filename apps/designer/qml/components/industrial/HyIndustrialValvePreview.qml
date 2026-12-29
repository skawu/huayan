pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// 设计时预览构件：渲染设计态阀门（开度/状态）。实时值由运行态 HyIndustrialValveRuntime.qml
// 经 tagManager 绑定，不冒充实时工况。属性名对齐资产 bindableProperties。
Item {
    id: root
    property bool offlinePreview: false
    property string tagFreshness: ""
    property string tagConnectivity: ""
    property string title: "阀门"
    property var hasAlarm: undefined
    readonly property bool observedAlarm: !root.offlinePreview && root.tagFreshness !== "never-observed"
        && root.tagFreshness !== "stale" && root.hasAlarm === true
    property var openPercent: null    // 开度 0~100
    property var medium: ""

    // 正式 descriptor 的开度是 double；只接受真正的 number 与有限范围。
    // 数字文本/布尔/数组一律不在这里用 Number 猜测，避免 "0x10"、false、[42.5] 冒充有效开度。
    readonly property bool openProvided: !root.offlinePreview && root.tagFreshness !== "never-observed" && root.openPercent !== undefined
        && root.openPercent !== null && String(root.openPercent).trim() !== ""
    readonly property bool hasOpen: !root.offlinePreview && root.tagFreshness !== "never-observed" && typeof root.openPercent === "number"
        && isFinite(root.openPercent) && root.openPercent >= 0 && root.openPercent <= 100
    readonly property bool openInvalid: root.openProvided && !root.hasOpen
    readonly property real openPct: root.hasOpen ? root.openPercent : 0
    readonly property var presentation: root.offlinePreview ? StatusSemantics.sample(undefined, "never-observed", 2, "unknown", false)
        : root.tagFreshness === "stale" || root.tagFreshness === "never-observed"
            ? StatusSemantics.sample(undefined, root.tagFreshness, 2, root.tagConnectivity, false)
            : StatusSemantics.device("valve", root.openPercent, root.hasAlarm, undefined, undefined)
    readonly property string statusText: root.presentation.text
    readonly property color statusColor: root.presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical")
      : root.presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning") : root.presentation.tone === "good" ? HyTokens.authoredColor("stateGood")
      : root.hasOpen ? HyTokens.authoredColor("textSecondary") : HyTokens.authoredColor("textDisabled")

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
            visible: true
            Rectangle {
                width: 6; height: 6; radius: 3
                color: root.tagFreshness === "stale" ? HyTokens.authoredColor("stateWarning")
                    : root.observedAlarm ? HyTokens.authoredColor("stateCritical")
                    : root.openInvalid ? HyTokens.authoredColor("stateWarning")
                    : root.hasOpen ? HyTokens.authoredColor("stateGood") : HyTokens.authoredColor("textDisabled")
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                objectName: "valveSourceBadge"
                text: root.tagFreshness === "stale" ? "历史模拟 · 非现场"
                    : root.hasOpen ? "设计/模拟 · 非现场"
                    : root.observedAlarm ? "报警 · 开度未知"
                    : root.openInvalid ? "无效开度"
                    : "未接入 / 无数据"
                color: HyTokens.authoredColor("textSecondary"); font.pixelSize: 9
            }
        }

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            // 工艺本体：中性阀门 SVG，不带固定开度或运行色；开度/状态在右侧表现层。
            Item {
                id: valveGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.44, parent.height * 1.625))
                height: width / 1.625
                anchors.verticalCenter: parent.verticalCenter
                clip: true
                Image {
                    id: valveGraphic
                    width: 260
                    height: 160
                    anchors.centerIn: parent
                    scale: Math.min(valveGraphicBox.width / 260, valveGraphicBox.height / 160)
                    transformOrigin: Item.Center
                    source: "qrc:/assets/primitives/devices/fluid/device-valve-industrial-neutral-candidate.svg"
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
            }

            Column {
                width: parent.width - valveGraphicBox.width - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Row {
                    width: parent.width
                    spacing: 6
                    Rectangle { width: 8; height: 8; radius: 4; color: root.statusColor; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: root.title; color: HyTokens.authoredColor("textPrimary"); font.pixelSize: 13; font.bold: true; elide: Text.ElideRight; width: parent.width - 14 }
                }
                Text {
                    objectName: "valveOpeningText"
                    text: root.hasOpen ? ("开度 " + root.openPct + " %")
                        : root.openInvalid ? "开度 — · 无效值" : "开度 —"
                    color: root.hasOpen ? HyTokens.authoredColor("textPrimary") : HyTokens.authoredColor("textDisabled")
                    font.pixelSize: 12
                }
                Text {
                    objectName: "valveStatusText"
                    text: root.statusText
                    color: root.statusColor
                    font.pixelSize: 11
                }
            }
        }
    }
}
