pragma ComponentBehavior: Bound

// #1177 B｜上下文资源树（HY-UX-DES-002「一级活动栏 → 上下文资源树 → 编辑器页签」第二层）。
// 全部节点来自壳对当前工程唯一权威 ProjectDocument 的只读投影（画面/点位/数据源），
// 不缓存第二份工程事实；未打开工程时显式空态，绝不用固定演示工程冒充真实资源。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    property string projectName: ""
    property bool projectReady: false
    property var projectPages: []
    property var projectTags: []
    property var dataSources: []
    property var workspacePages: []
    property string workspaceLabel: ""
    property string activePageId: ""

    property bool screensExpanded: true
    property bool tagsExpanded: true
    property bool sourcesExpanded: true

    signal pageActivated(string pageId)
    signal screenResourceActivated(string pageId)
    signal tagResourceActivated(string tagName)
    signal overviewActivated()

    component TreeRow: Rectangle {
        id: treeRow
        required property string label
        property string meta: ""
        property int indent: 0
        property bool selected: false
        property bool expandable: false
        property bool expanded: false
        signal rowClicked()

        width: parent ? parent.width : 0
        implicitHeight: 28
        radius: HyTokens.radiusSm
        color: treeRow.selected ? HyTokens.selectionBackground
               : rowHover.hovered ? HyTokens.surfacePanelAlt : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8 + treeRow.indent
            anchors.rightMargin: 8
            spacing: 6

            Text {
                visible: treeRow.expandable
                text: treeRow.expanded ? "▾" : "▸"
                color: HyTokens.textSecondary
                font.pixelSize: 10
                font.family: HyTokens.fontFamily
                Layout.preferredWidth: 10
            }
            Item {
                visible: !treeRow.expandable
                Layout.preferredWidth: 10
                Layout.preferredHeight: 1
            }

            Text {
                text: treeRow.label
                color: treeRow.selected ? HyTokens.selectionText : HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeControl
                font.family: HyTokens.fontFamily
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text {
                visible: treeRow.meta.length > 0
                text: treeRow.meta
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
            }
        }

        HoverHandler { id: rowHover }
        TapHandler { onTapped: treeRow.rowClicked() }
    }

    component SectionLabel: Text {
        required property string label
        text: label
        color: HyTokens.textSecondary
        font.pixelSize: HyTokens.fontSizeCaption
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
        Layout.topMargin: 6
        Layout.bottomMargin: 2
    }

    Flickable {
        anchors.fill: parent
        contentHeight: treeColumn.implicitHeight + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: treeColumn
            width: parent.width - 8
            x: 4
            y: 8
            spacing: 1

            // 工程上下文：随 currentProject 变化，不再显示固定演示工程。
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 52
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 7
                    spacing: 2

                    Text {
                        text: root.projectReady && root.projectName.length > 0 ? root.projectName : "未打开工程"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeBody
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: root.projectReady ? "当前工程 · 资源树随工程变化" : "在 P01 选择、新建或导入工程"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                TapHandler { onTapped: root.overviewActivated() }
            }

            SectionLabel { label: "工程资源" }

            TreeRow {
                label: root.projectReady && root.projectName.length > 0 ? root.projectName : "（无工程）"
                meta: "工程"
                expandable: true
                expanded: true
                onRowClicked: root.overviewActivated()
            }

            TreeRow {
                label: "画面"
                meta: root.projectPages.length + " 页"
                indent: 14
                expandable: true
                expanded: root.screensExpanded
                onRowClicked: root.screensExpanded = !root.screensExpanded
            }
            Repeater {
                model: root.screensExpanded ? root.projectPages : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.label || modelData.id || "画面"
                    meta: "画面"
                    indent: 30
                    onRowClicked: root.screenResourceActivated(modelData.id || modelData.label || "")
                }
            }
            Text {
                visible: root.screensExpanded && root.projectPages.length === 0
                text: "　暂无画面页"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            TreeRow {
                label: "点位 / Tag"
                meta: root.projectTags.length + " 点"
                indent: 14
                expandable: true
                expanded: root.tagsExpanded
                onRowClicked: root.tagsExpanded = !root.tagsExpanded
            }
            Repeater {
                model: root.tagsExpanded ? root.projectTags : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || "点位"
                    meta: modelData.unit ? modelData.unit : ""
                    indent: 30
                    onRowClicked: root.tagResourceActivated(modelData.name || "")
                }
            }
            Text {
                visible: root.tagsExpanded && root.projectTags.length === 0
                text: "　暂无点位定义"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            TreeRow {
                label: "数据源"
                meta: root.dataSources.length + " 源"
                indent: 14
                expandable: true
                expanded: root.sourcesExpanded
                onRowClicked: root.sourcesExpanded = !root.sourcesExpanded
            }
            Repeater {
                model: root.sourcesExpanded ? root.dataSources : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || modelData.id || "数据源"
                    meta: "源"
                    indent: 30
                }
            }
            Text {
                visible: root.sourcesExpanded && root.dataSources.length === 0
                text: "　暂无数据源"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.topMargin: 8
                color: HyTokens.borderSubtle
            }

            SectionLabel { label: "工作区页面 · " + root.workspaceLabel }

            Repeater {
                model: root.workspacePages
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.title
                    meta: modelData.id
                    selected: modelData.id === root.activePageId
                    onRowClicked: root.pageActivated(modelData.id)
                }
            }
        }
    }
}
