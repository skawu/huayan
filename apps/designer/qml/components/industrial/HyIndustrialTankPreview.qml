pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：渲染设计态储罐液位。此处只展示**设计态示例值**，
// 实时值由运行态 HyIndustrialTankRuntime.qml 经 tagManager 绑定，不冒充实时工况。
// 属性名对齐规范词汇（bindableProperties），与运行态共用一套，消除设计/运行词汇分叉。
Item {
    id: root
    property string title: "储罐"
    property bool hasAlarm: false
    property var level: null          // 液位百分比 0~100
    property var temperature: null    // ℃
    property var capacity: null       // m³

    readonly property bool hasLevel: root.level !== undefined && root.level !== null && String(root.level) !== ""
    readonly property real levelPct: root.hasLevel ? Math.max(0, Math.min(100, parseFloat(root.level))) : 62
    readonly property color statusColor: root.hasAlarm ? HyTokens.stateCritical
        : (root.levelPct > 90 ? HyTokens.stateWarning : HyTokens.stateGood)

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
            visible: !root.hasLevel
            Rectangle { width: 6; height: 6; radius: 3; color: HyTokens.stateWarning; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "设计态示例"; color: HyTokens.textSecondary; font.pixelSize: 9 }
        }

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            // 权威图形：与 Runtime 共用的 HyTank（圆柱罐体 + 动画液位 + 进出料管道 + 液位/容量标注）。
            // 按竖向比例放入窄区，避免横向拉伸；level 0~100 与资产 level 同词。
            Item {
                id: tankGraphicBox
                width: Math.max(48, Math.min(parent.width * 0.4, 90))
                height: parent.height
                clip: true
                // HyTank 按 80×120 竖向设计：用原生尺寸居中再等比缩放，避免横向拉伸。
                Loader {
                    id: tankGraphic
                    width: 80
                    height: 120
                    anchors.centerIn: parent
                    scale: Math.min(tankGraphicBox.width / 80, tankGraphicBox.height / 120)
                    transformOrigin: Item.Center
                    source: "qrc:/apps/common/qml/components/equipment/HyTank.qml"
                }
            }
            Binding { target: tankGraphic.item; property: "level"; value: root.levelPct; when: tankGraphic.status === Loader.Ready }
            Binding { target: tankGraphic.item; property: "temperature"; value: Number(root.temperature) || 0; when: tankGraphic.status === Loader.Ready }
            Binding { target: tankGraphic.item; property: "capacity"; value: Number(root.capacity) || 1000; when: tankGraphic.status === Loader.Ready }
            Binding { target: tankGraphic.item; property: "hasAlarm"; value: root.hasAlarm; when: tankGraphic.status === Loader.Ready }
            Binding { target: tankGraphic.item; property: "currentState"; value: root.hasAlarm ? 2 : 0; when: tankGraphic.status === Loader.Ready }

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
                        color: HyTokens.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                        width: parent.width - 14
                    }
                }
                Text {
                    text: "液位 " + (root.hasLevel ? root.level : "示例 62") + "%"
                    color: HyTokens.textPrimary
                    font.pixelSize: 12
                }
                Text {
                    text: (root.temperature !== undefined && root.temperature !== null && String(root.temperature) !== "")
                        ? ("温度 " + root.temperature + " ℃")
                        : "未连接实时数据（设计态示例）"
                    color: HyTokens.textSecondary
                    font.pixelSize: 10
                    elide: Text.ElideRight
                    width: parent.width
                }
            }
        }
    }
}
