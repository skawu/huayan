pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "../../../../common/qml/theme" as SharedTokens

// 设计态预览：只展示**设计态示例状态**，实时状态由运行态经 tagManager 绑定。
Item {
    id: root
    property bool offlinePreview: false
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    // Design-time counterpart of the status-light component's showLabel.
    // Default true preserves the existing visual; a model-supplied false
    // must actually hide the label rather than throwing during projection.
    property bool showLabel: true
    property bool on: false
    property string status: "normal"   // normal | warning | alarm

    readonly property bool compact: root.height > 0 && root.height < 120
    // 设计态未显式给定 on 时，默认点亮为「正常」以展示图元形态；
    // 一旦正式绑定运行态，on/status 会被真实值覆盖。
    readonly property bool shownOn: !root.offlinePreview && root.on
    readonly property string shownStatus: root.status || "normal"
    readonly property color dotColor: !root.shownOn ? HyTokens.textDisabled
        : (root.shownStatus === "alarm" ? HyTokens.stateCritical
           : (root.shownStatus === "warning" ? HyTokens.stateWarning : HyTokens.stateGood))
    readonly property string statusText: root.offlinePreview ? "无观测数据" : !root.shownOn ? "停止（设计态）"
        : (root.shownStatus === "alarm" ? "告警"
           : (root.shownStatus === "warning" ? "预警" : "正常"))

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.offlinePreview ? HyTokens.borderSubtle
                     : root.shownStatus === "alarm" ? HyTokens.stateCritical
                     : (root.shownStatus === "warning" ? HyTokens.stateWarning : HyTokens.borderSubtle)

        Row {
            anchors.fill: parent
            anchors.margins: root.compact ? 8 : 12
            spacing: root.compact ? 8 : 12

            Rectangle {
                width: root.compact ? 14 : 20
                height: width
                radius: width / 2
                color: root.dotColor
                anchors.verticalCenter: parent.verticalCenter
            }

            Column {
                width: parent.width - (root.compact ? 22 : 32)
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Text {
                    visible: root.showLabel
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.textPrimary
                    font.pixelSize: root.compact ? 11 : 13
                    font.bold: true
                    elide: Text.ElideRight
                    width: parent.width
                }
                Text {
                    text: root.statusText
                    color: root.dotColor
                    font.pixelSize: root.compact ? 10 : 12
                }
                Text {
                    visible: !root.compact
                    text: root.offlinePreview ? "离线只读 · 未连接实时数据" : "设计态示例 · 未连接实时数据"
                    color: HyTokens.textSecondary
                    font.pixelSize: 10
                }
            }
        }
    }
}
