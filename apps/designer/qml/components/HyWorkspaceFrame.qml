pragma ComponentBehavior: Bound

// Designer 统一工作区交互骨架：资源对象 → 对象编辑器 → 上下文检查器。
// 工作区本身由 Shell 一级活动栏承载；本框架负责工作区内部的统一三栏结构与操作规则：
//   - 左：该类工作区的资源对象列表（工业对象/应用/表现组件，或数据源/点位/连接）；
//   - 中：所选对象的编辑器（真实命令，不伪造未实现能力）；
//   - 右：所选对象的上下文检查器（只读事实/详细属性，按选择联动）。
// 空态由宿主提供，不使用演示数据冒充真实资源。全部取色/间距来自 HyTokens。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root

    property string resourcesTitle: "资源"
    property var resources: []
    property string selectedResourceId: ""
    property string editorTitle: "编辑器"
    property string inspectorTitle: "上下文检查器"
    property string emptyHint: "请先选择一个资源对象"
    property int resourcesWidth: 240
    property int inspectorWidth: 260

    signal resourceSelected(string resourceId)

    color: HyTokens.surfaceCanvas

    RowLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm

        // ── 第一列：资源对象 ──
        Rectangle {
            Layout.preferredWidth: root.resourcesWidth
            Layout.fillHeight: true
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceSm
                spacing: HyTokens.spaceXs

                Label {
                    text: root.resourcesTitle
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.bold: true
                    font.family: HyTokens.fontFamily
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: HyTokens.borderSubtle
                }
                ListView {
                    id: resourceList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: root.resources
                    delegate: ItemDelegate {
                        required property var modelData
                        width: resourceList.width
                        text: modelData.label || modelData.name || modelData.id || ""
                        highlighted: modelData.id === root.selectedResourceId
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        onClicked: root.resourceSelected(modelData.id || "")
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: root.resources.length === 0
                    text: root.emptyHint
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ── 第二列：对象编辑器（宿主注入真实编辑内容） ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                spacing: HyTokens.spaceSm

                Label {
                    text: root.editorTitle
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.bold: true
                    font.family: HyTokens.fontFamily
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: HyTokens.borderSubtle
                }
                Item {
                    id: editorSlot
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }

        // ── 第三列：上下文检查器（宿主注入所选对象的事实/属性） ──
        Rectangle {
            Layout.preferredWidth: root.inspectorWidth
            Layout.fillHeight: true
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceSm
                spacing: HyTokens.spaceXs

                Label {
                    text: root.inspectorTitle
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.bold: true
                    font.family: HyTokens.fontFamily
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: HyTokens.borderSubtle
                }
                Item {
                    id: inspectorSlot
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }
    }

    // 宿主把真实编辑/检查内容注入对应槽位，不复制工程事实。
    property alias editorContent: editorSlot.data
    property alias inspectorContent: inspectorSlot.data
}
