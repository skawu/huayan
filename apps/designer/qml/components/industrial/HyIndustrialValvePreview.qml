pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 设计时预览构件：渲染设计态阀门（开度/状态）。实时值由运行态 HyIndustrialValveRuntime.qml
// 经 tagManager 绑定，不冒充实时工况。属性名对齐资产 bindableProperties。
Item {
    id: root
    property string title: "阀门"
    property bool hasAlarm: false
    property var openPercent: null    // 开度 0~100
    property var medium: ""

    // 缺值与非法值不钳制为默认开度；合法 0% 仍是真实的关闭状态。
    readonly property bool hasOpen: {
        if (root.openPercent === undefined || root.openPercent === null || String(root.openPercent).trim() === "") return false
        const v = Number(root.openPercent)
        return isFinite(v) && v >= 0 && v <= 100
    }
    readonly property real openPct: root.hasOpen ? Number(root.openPercent) : 0
    readonly property color statusColor: !root.hasOpen ? HyTokens.textDisabled
        : root.hasAlarm ? HyTokens.stateCritical
        : (root.openPct > 0 ? HyTokens.stateGood : HyTokens.textSecondary)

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
            visible: !root.hasOpen
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.textDisabled; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "未接入 / 无数据"; color: HyTokens.textSecondary; font.pixelSize: 9 }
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
                    Text { text: root.title; color: HyTokens.textPrimary; font.pixelSize: 13; font.bold: true; elide: Text.ElideRight; width: parent.width - 14 }
                }
                Text {
                    text: root.hasOpen ? ("开度 " + String(root.openPercent) + " %") : "开度 —"
                    color: root.hasOpen ? HyTokens.textPrimary : HyTokens.textDisabled
                    font.pixelSize: 12
                }
                Text {
                    text: root.hasOpen
                        ? ((root.openPct > 0 ? "开启 " + root.openPct + " %" : "关闭 0%") + (root.hasAlarm ? " · 故障" : ""))
                        : "未接入 / 无数据"
                    color: root.hasOpen && root.hasAlarm ? HyTokens.stateCritical : HyTokens.textSecondary
                    font.pixelSize: 11
                }
            }
        }
    }
}
