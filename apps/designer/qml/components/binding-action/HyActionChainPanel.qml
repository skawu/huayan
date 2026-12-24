pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "."

import "../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: chainPanel
    Layout.fillWidth: true
    Layout.fillHeight: true
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm

        Label {
            text: "动作链编排"
            color: HyTokens.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceSm

            // Trigger card
            Rectangle {
                id: triggerCard
                Layout.fillWidth: true
                Layout.preferredHeight: 106
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: trHover.hovered ? Qt.lighter(HyTokens.brandPrimaryHover, 1.1) : HyTokens.brandPrimaryHover
                Behavior on border.color { ColorAnimation { duration: 120 } }

                HoverHandler { id: trHover }

                Column {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: 5
                    Text { text: "触发源"; color: HyTokens.textSecondary; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                    Text { text: "单击"; color: HyTokens.textPrimary; font.pixelSize: 18; font.bold: true; font.family: HyTokens.fontFamily }
                    Text { text: "1#皮带机图元"; color: HyTokens.brandPrimaryHover; font.pixelSize: 11; font.family: HyTokens.fontCodeFamily }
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
            radius: HyTokens.radiusMd
            color: HyTokens.surfaceCanvaser
            border.width: 1
            border.color: tokens.colorBorderSoft

            Text {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                text: "执行策略\n- 执行前弹出二次确认\n- 命令写入超时：3000ms\n- 成功后写操作日志\n- 失败时弹出错误并保留动作上下文\n- 报警触发时禁止启动命令"
                color: HyTokens.textSecondary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
            }
        }
    }

    component FlowArrow: Text {
        text: "→"
        color: HyTokens.brandPrimaryHover
        font.pixelSize: 24
        font.bold: true
        Layout.alignment: Qt.AlignVCenter
    }
}
