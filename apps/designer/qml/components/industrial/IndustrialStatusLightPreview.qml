pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../common/qml/theme" as SharedTokens

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态状态指示灯。
// 实时值由运行态 IndustrialStatusLightRuntime.qml 经 tagManager 绑定，这里只展示设计态。
// 颜色全部走共享令牌宿主，不再写死散值（qml-style-scatter 门禁）。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    property bool on: true
    property string status: "normal"   // normal | warning | alarm

    readonly property color dotColor: !root.on ? tokens.pageTextMuted
        : (root.status === "alarm" ? tokens.stateDanger
           : (root.status === "warning" ? tokens.stateWarning : tokens.stateSuccess))

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: tokens.colorBgBase
        border.width: 1
        border.color: root.on ? (root.status === "alarm" ? tokens.stateDanger
                                 : (root.status === "warning" ? tokens.stateWarning : tokens.colorBorder))
                              : tokens.colorBorder

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            Rectangle {
                width: 14
                height: 14
                radius: 7
                color: root.dotColor
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Text {
                    text: !root.on ? "停止"
                         : (root.status === "alarm" ? "报警"
                            : (root.status === "warning" ? "预警" : "正常"))
                    color: root.dotColor
                    font.pixelSize: 11
                }
            }
        }
    }
}
