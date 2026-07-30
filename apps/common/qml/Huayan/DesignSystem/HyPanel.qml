pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyPanel —— 面板/表面容器原语。
// 非交互控件：状态为 Default；通过 elevation(0..3) 表达阴影层级。
// 阴影用统一令牌（shadowColor / 偏移 / 透明度）表达，不做逐控件硬编码。
Item {
    id: root
    implicitWidth: 240 // hy-allow-geometry: 默认占位宽度，供使用方布局覆盖，非冻结样式
    implicitHeight: 140 // hy-allow-geometry: 默认占位高度，供使用方布局覆盖，非冻结样式

    property string title: ""
    property int elevation: 1          // 0 无阴影, 1 低, 2 中, 3 高
    property int padding: HyTokens.spaceMd
    default property alias content: body.data

    readonly property real _shadowAlpha: {
        switch (root.elevation) {
        case 1: return HyTokens.shadowAlphaLow
        case 2: return HyTokens.shadowAlphaMid
        case 3: return HyTokens.shadowAlphaHigh
        default: return 0
        }
    }
    readonly property int _shadowOffsetY: {
        switch (root.elevation) {
        case 1: return HyTokens.shadowOffsetYLow
        case 2: return HyTokens.shadowOffsetYMid
        case 3: return HyTokens.shadowOffsetYHigh
        default: return 0
        }
    }
    readonly property string controlState: "default"

    // 阴影层（统一令牌，无模糊的确定性偏移阴影，保证离屏渲染一致）。
    Rectangle {
        visible: root._shadowAlpha > 0
        anchors.fill: surface
        anchors.topMargin: root._shadowOffsetY
        color: HyTokens.shadowColor
        opacity: root._shadowAlpha
        radius: surface.radius
    }

    Rectangle {
        id: surface
        anchors.fill: parent
        radius: HyTokens.radiusLg
        color: HyTheme.surfacePanel
        border.color: HyTheme.borderSubtle
        border.width: HyTokens.borderWidthDefault
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.padding
        spacing: HyTokens.spaceSm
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
    }
}
