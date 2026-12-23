pragma ComponentBehavior: Bound

// 兼容导入与迁移入口：当前版本不提供可操作的旧格式迁移。
// 旧实现用定时器生成固定检查项与「导入完成（模拟）」，会误导用户以为迁移已执行。
// 这里如实说明不可用，并给出正常打开 .hy 的路径；不保留任何假的检查/导入操作。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfaceCanvas

    signal openProjectRequested()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceLg
        spacing: HyTokens.spaceSm

        Text {
            text: "兼容导入与迁移"
            color: HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizeWorkspaceTitle
            font.weight: HyTokens.fontWeightTitle
            font.family: HyTokens.fontFamily
        }
        Text {
            text: "低版本工程格式的自动转换与迁移当前不可用。"
            color: HyTokens.stateWarning
            font.pixelSize: HyTokens.fontSizeBody
            font.family: HyTokens.fontFamily
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.maximumWidth: 760
            implicitHeight: body.implicitHeight + 2 * HyTokens.spaceLg
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle

            ColumnLayout {
                id: body
                anchors.fill: parent
                anchors.margins: HyTokens.spaceLg
                spacing: HyTokens.spaceSm

                Text {
                    text: "· 现有 .hy 工程请通过「打开工程」正常载入；打开失败会明确提示原因，不会改动原文件。"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Text {
                    text: "· 本版本不生成模拟兼容性报告，也不执行迁移；如需迁移旧格式，请使用对应版本的转换工具。"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                Button {
                    text: "打开 .hy 工程"
                    Layout.topMargin: HyTokens.spaceSm
                    implicitHeight: 36
                    onClicked: root.openProjectRequested()
                }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
