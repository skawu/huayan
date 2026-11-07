import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计时预览构件：只展示**设计态示例**，实时值由运行态经 tagManager 绑定。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    property bool on: false
    property string status: "normal"   // normal | warning | alarm

    readonly property color dotColor: !root.on ? HyTokens.textDisabled
        : (root.status === "alarm" ? HyTokens.stateCritical
           : (root.status === "warning" ? HyTokens.stateWarning : HyTokens.stateGood))

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: HyTokens.borderSubtle

        Row {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 10

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 14
                height: 14
                radius: 7
                color: root.dotColor
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.textPrimary
                    font.pixelSize: 12
                    font.bold: true
                }
                Text {
                    text: "设计态示例 · 未连接实时数据"
                    color: HyTokens.textSecondary
                    font.pixelSize: 10
                }
            }
        }
    }
}
