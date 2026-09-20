pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."
import "."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: chainPanel
    Layout.fillWidth: true
    Layout.fillHeight: true
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        Label {
            text: "动作链编排"
            color: HyPrototypeTheme.ink
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingSm

            // Trigger card
            Rectangle {
                id: triggerCard
                Layout.fillWidth: true
                Layout.preferredHeight: 106
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: trHover.hovered ? Qt.lighter(HyPrototypeTheme.highlight, 1.1) : HyPrototypeTheme.highlight
                Behavior on border.color { ColorAnimation { duration: 120 } }

                HoverHandler { id: trHover }

                Column {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.marginPage
                    spacing: 5
                    Text { text: "触发源"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                    Text { text: "单击"; color: HyPrototypeTheme.ink; font.pixelSize: 18; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "1#皮带机图元"; color: HyPrototypeTheme.highlight; font.pixelSize: 11; font.family: HyPrototypeTheme.monoFont }
                }
            }

            FlowArrow {}

            HyActionChainCard { indexText: "1"; title: "权限检查"; note: "control.belt.start" }
            FlowArrow {}
            HyActionChainCard { indexText: "2"; title: "打开详情弹窗"; note: "BeltDetailPanel" }
            FlowArrow {}
            HyActionChainCard { indexText: "3"; title: "写入启动命令"; note: "Belt101.startCommand=true" }
            FlowArrow {}
            HyActionChainCard { indexText: "4"; title: "联动视频"; note: "Camera101" }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.bgDarker
            border.width: 1
            border.color: tokens.colorBorderSoft

            Text {
                anchors.fill: parent
                anchors.margins: HyPrototypeTheme.marginPage
                text: "执行策略\n- 执行前弹出二次确认\n- 命令写入超时：3000ms\n- 成功后写操作日志\n- 失败时弹出错误并保留动作上下文\n- 报警触发时禁止启动命令"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }
    }

    component FlowArrow: Text {
        text: "→"
        color: HyPrototypeTheme.highlight
        font.pixelSize: 24
        font.bold: true
        Layout.alignment: Qt.AlignVCenter
    }
}
