pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/theme" as SharedTokens

// 设计态预览：只展示**设计态示例状态**，实时状态由运行态经 tagManager 绑定。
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
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 3
            Text {
                text: "● " + ((root.label && root.label.length > 0) ? root.label : root.title)
                color: root.dotColor; font.pixelSize: 13; font.bold: true
            }
            Text {
                text: "设计态示例 · 未连接实时数据"
                color: HyTokens.textSecondary; font.pixelSize: 10
            }
        }
    }
}
