pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../common/qml/theme" as SharedTokens

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态「标签 + 数值 + 状态点」。
// 实时值由运行态 IndustrialLabeledValueRuntime.qml 经 tagManager 绑定，这里只展示设计态。
// 颜色全部走共享令牌宿主，不再写死散值（qml-style-scatter 门禁）。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "标签数值"
    property string label: ""
    property var value: "--"
    property string unit: ""
    property string status: "normal"   // normal | warning | alarm
    property bool emphasis: false

    readonly property color dotColor: root.status === "alarm" ? tokens.stateDanger
        : (root.status === "warning" ? tokens.stateWarning : tokens.stateSuccess)

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: root.emphasis ? tokens.pageSurfaceRaised : tokens.colorBgBase
        border.width: 1
        border.color: tokens.colorBorder

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: tokens.pageTextSecondary
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                RowLayout {
                    spacing: 4
                    Text {
                        text: (root.value !== undefined && root.value !== null) ? String(root.value) : "--"
                        color: tokens.onAccentText
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Text {
                        text: root.unit ? root.unit : ""
                        color: tokens.pageTextSecondary
                        font.pixelSize: 12
                    }
                }
            }
            Rectangle {
                width: 10
                height: 10
                radius: 5
                color: root.dotColor
            }
        }
    }
}
