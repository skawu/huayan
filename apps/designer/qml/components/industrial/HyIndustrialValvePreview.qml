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

    readonly property bool hasOpen: root.openPercent !== undefined && root.openPercent !== null && String(root.openPercent) !== ""
    readonly property real openPct: root.hasOpen ? Math.max(0, Math.min(100, parseFloat(root.openPercent))) : 50
    readonly property color statusColor: root.hasAlarm ? HyTokens.stateCritical
        : (root.openPct > 0 ? HyTokens.stateGood : HyTokens.textDisabled)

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
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.stateWarning; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "设计态示例"; color: HyTokens.textSecondary; font.pixelSize: 9 }
        }

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            // 权威图形：与 Runtime 共用的 HyValve（阀体 + 闸板开度 + 手轮 + 流向箭头）。
            // 按竖向比例放入窄区，避免横向拉伸；opening 0~100 与资产 openPercent 同词。
            Item {
                id: valveGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.4, 80))
                height: parent.height
                clip: true
                // HyValve 按 60×100 竖向设计：用原生尺寸居中再等比缩放，避免横向拉伸。
                Loader {
                    id: valveGraphic
                    width: 60
                    height: 100
                    anchors.centerIn: parent
                    scale: Math.min(valveGraphicBox.width / 60, valveGraphicBox.height / 100)
                    transformOrigin: Item.Center
                    source: "qrc:/apps/common/qml/components/equipment/HyValve.qml"
                }
            }
            Binding { target: valveGraphic.item; property: "opening"; value: root.openPct; when: valveGraphic.status === Loader.Ready }
            Binding { target: valveGraphic.item; property: "hasAlarm"; value: root.hasAlarm; when: valveGraphic.status === Loader.Ready }
            Binding { target: valveGraphic.item; property: "currentState"; value: root.hasAlarm ? 2 : 0; when: valveGraphic.status === Loader.Ready }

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
                    text: "开度 " + (root.hasOpen ? root.openPercent : "示例 50") + "%"
                    color: HyTokens.textPrimary
                    font.pixelSize: 12
                }
                Text {
                    text: (root.openPct > 0 ? "开启" : "关闭") + (root.hasAlarm ? " · 故障" : "")
                    color: root.hasAlarm ? HyTokens.stateCritical : HyTokens.textSecondary
                    font.pixelSize: 11
                }
                Text {
                    visible: !root.hasOpen
                    text: "未连接实时数据（设计态示例）"
                    color: HyTokens.textSecondary
                    font.pixelSize: 9
                    elide: Text.ElideRight
                    width: parent.width
                }
            }
        }
    }
}
