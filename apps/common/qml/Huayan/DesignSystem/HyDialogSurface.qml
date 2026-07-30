pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyDialogSurface —— 对话框表面原语（含遮罩与标题/内容/操作区）。
// 非交互容器：状态为 Default；遮罩与高阴影均来自统一令牌。
Item {
    id: root
    implicitWidth: 420 // hy-allow-geometry: 默认占位宽度，供使用方布局覆盖，非冻结样式
    implicitHeight: 240 // hy-allow-geometry: 默认占位高度，供使用方布局覆盖，非冻结样式

    property string title: ""
    default property alias content: body.data
    property alias actions: actionsRow.data

    readonly property string controlState: "default"

    // 模态遮罩（统一令牌 surfaceOverlay + shadowAlphaOverlay）。
    Rectangle {
        anchors.fill: parent
        color: HyTokens.surfaceOverlay
        opacity: HyTokens.shadowAlphaOverlay
    }

    // 高阴影层。
    Rectangle {
        id: shadow
        anchors.fill: dialog
        anchors.topMargin: HyTokens.shadowOffsetYHigh
        color: HyTokens.shadowColor
        opacity: HyTokens.shadowAlphaHigh
        radius: dialog.radius
    }

    Rectangle {
        id: dialog
        width: root.implicitWidth
        height: root.implicitHeight
        anchors.centerIn: parent
        radius: HyTokens.radiusLg
        color: HyTheme.surfacePanel
        border.color: HyTheme.borderSubtle
        border.width: HyTokens.borderWidthDefault
    }

    ColumnLayout {
        anchors.fill: dialog
        anchors.margins: HyTokens.spaceLg
        spacing: HyTokens.spaceMd

        Text {
            visible: root.title !== ""
            text: root.title
            color: HyTheme.textPrimary
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizePanelTitle
            font.weight: HyTheme.fontWeightTitle
        }
        Item {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
        RowLayout {
            id: actionsRow
            Layout.alignment: Qt.AlignRight
            spacing: HyTokens.controlGap
        }
    }
}
