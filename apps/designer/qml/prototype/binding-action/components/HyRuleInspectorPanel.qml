pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: inspectPanel
    Layout.preferredWidth: 330
    Layout.fillHeight: true
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    property string currentItem: "颜色绑定"
    property string targetProp: "fillColor"
    property string dataSource: "Belt101.faultState"
    property string ruleType: "枚举映射"
    property string defaultValue: tokens.pageTextDim

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        Label {
            text: "规则 Inspector"
            color: HyPrototypeTheme.ink
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        InspectLine { label: "当前项"; value: inspectPanel.currentItem }
        InspectLine { label: "目标属性"; value: inspectPanel.targetProp }
        InspectLine { label: "数据源"; value: inspectPanel.dataSource }
        InspectLine { label: "规则类型"; value: inspectPanel.ruleType }
        InspectLine { label: "默认值"; value: inspectPanel.defaultValue }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 150
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            Text {
                anchors.fill: parent
                anchors.margins: HyPrototypeTheme.marginPage
                // 说明文本不写十六进制色值：对使用者是噪声，且会被「散值门禁」按词法计为散值
                // （它并非样式值）。语义保留（故障红/运行绿/停止灰）。
                text: "规则预览\ntrue  → 故障红\nfalse + run=true → 运行绿\nfalse + run=false → 停止灰"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.monoFont
                wrapMode: Text.WordWrap
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 132
            radius: HyPrototypeTheme.radiusMd
            color: tokens.shadowColorBase
            border.width: 1
            border.color: tokens.pageWarning

            Text {
                anchors.fill: parent
                anchors.margins: HyPrototypeTheme.marginPage
                text: "校验结果\n✓ 数据源存在\n✓ 类型匹配 bool\n△ 动作链第 3 步需要二次确认\n✓ 联动视频 Camera101 已配置"
                color: tokens.pageWarning
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }

    component InspectLine: Rectangle {
        property string label: ""
        property string value: ""

        Layout.fillWidth: true
        implicitHeight: 30
        color: lineHover.hovered ? Qt.lighter(HyPrototypeTheme.panel, 1.06) : "transparent"
        Behavior on color { ColorAnimation { duration: 100 } }

        HoverHandler { id: lineHover }

        RowLayout {
            anchors.fill: parent
            Label {
                text: label
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                Layout.preferredWidth: 82
                font.family: HyPrototypeTheme.bodyFont
            }
            Label {
                text: value
                color: HyPrototypeTheme.ink
                font.pixelSize: 12
                Layout.fillWidth: true
                font.family: HyPrototypeTheme.monoFont
                elide: Text.ElideRight
            }
        }
    }
}
