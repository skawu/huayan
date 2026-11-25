pragma ComponentBehavior: Bound

// 正式工作区空态：当前工程事实可读，但 Designer 尚无权威编辑能力时明确不可用。
// 不生成演示数据、不伪装可编辑、不宣称运行态；只提供真实导航出口。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root

    property var shellRoot: null
    property string title: ""
    property string reason: ""
    property var facts: []
    property string primaryActionText: ""
    property string primaryActionIntent: ""

    color: HyTokens.surfaceCanvas

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceLg
        spacing: HyTokens.spaceMd

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: root.title
                color: HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeWorkspaceTitle
                font.bold: true
                font.family: HyTokens.fontFamily
            }
            Rectangle {
                Layout.preferredHeight: 26
                Layout.preferredWidth: unavailableText.implicitWidth + 20
                radius: 13
                color: HyTokens.surfacePanelAlt
                border.width: 1; border.color: HyTokens.borderSubtle
                Label {
                    id: unavailableText
                    anchors.centerIn: parent
                    text: "当前不可用"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanel
            border.width: 1; border.color: HyTokens.borderSubtle
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceLg
                spacing: HyTokens.spaceMd
                Text {
                    Layout.fillWidth: true
                    text: {
                        let s = root.reason + "\n\n"
                        const rows = root.facts || []
                        for (let i = 0; i < rows.length; ++i)
                            s += (rows[i].label || "") + "：" + (rows[i].value || "") + "\n"
                        return s
                    }
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.WordWrap
                    lineHeight: 1.5
                }
            }
        }

        Item { Layout.fillWidth: true; Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            Button {
                visible: root.primaryActionText.length > 0
                text: root.primaryActionText
                onClicked: {
                    if (root.shellRoot && root.primaryActionIntent.length > 0)
                        root.shellRoot.navigateTo(root.primaryActionIntent, {})
                }
            }
            Item { Layout.fillWidth: true }
        }
    }
}
