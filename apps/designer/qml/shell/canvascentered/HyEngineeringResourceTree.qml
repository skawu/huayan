pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    required property var context
    color: HyTokens.surfacePanel
    property var collapsedPages: ({})
    readonly property string filter: search.text.trim().toLowerCase()
    function resetView() { search.text = ""; collapsedPages = ({}) }
    function collapsed(pageId) { return collapsedPages[pageId] === true }
    function toggle(pageId) {
        const next = Object.assign({}, collapsedPages)
        if (collapsed(pageId)) delete next[pageId]
        else next[pageId] = true
        collapsedPages = next
    }
    function matches(row) {
        return !filter || [row.title, row.type, row.pageId, row.itemId].some(value => String(value).toLowerCase().includes(filter))
    }
    readonly property var rows: {
        const source = context.resourceRows
        const result = []
        for (const page of source.filter(row => !row.itemId)) {
            const children = source.filter(row => row.pageId === page.pageId && !!row.itemId)
            const visibleChildren = !filter
                ? (collapsed(page.pageId) ? [] : children)
                : (matches(page) ? children : children.filter(matches))
            if (!filter || matches(page) || visibleChildren.length) {
                result.push(page)
                for (const child of visibleChildren) result.push(child)
            }
        }
        return result
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceSm
        spacing: HyTokens.spaceSm
        Label { text: "工程资源"; font.bold: true; font.pixelSize: HyTokens.fontSizePanelTitle; color: HyTokens.textPrimary }
        HyTextField {
            id: search
            objectName: "a1TreeSearch"
            Layout.fillWidth: true
            placeholder: "查找画面 / 图元"
            accessibleLabel: "查找工程资源"
        }
        Label { text: root.filter ? "筛选结果 · 保留所属画面" : "画面 / 图元"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
        ListView {
            id: list
            objectName: "a1TreeList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 1
            model: root.rows
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            delegate: RowLayout {
                id: row
                required property var modelData
                width: ListView.view.width - HyTokens.spaceXs
                spacing: 0
                readonly property bool pageRow: !modelData.itemId
                readonly property bool open: !!root.filter || !root.collapsed(modelData.pageId)
                HyToolButton {
                    objectName: "a1Expand-" + row.modelData.pageId
                    visible: row.pageRow
                    enabled: !root.filter
                    Layout.preferredWidth: HyTokens.iconSizeSm + 2 * HyTokens.controlPaddingX + HyTokens.controlGap
                    glyphPath: row.open ? "M 4 6 L 8 10 L 12 6" : "M 6 4 L 10 8 L 6 12"
                    tooltipText: row.open ? "收起画面图元" : "展开画面图元"
                    Accessible.name: tooltipText
                    onClicked: root.toggle(row.modelData.pageId)
                }
                Item { visible: !row.pageRow; Layout.preferredWidth: HyTokens.iconSizeSm + 2 * HyTokens.controlPaddingX + HyTokens.controlGap }
                HyListItemDelegate {
                    Layout.fillWidth: true
                    objectName: "a1Resource-" + row.modelData.pageId + "-" + row.modelData.itemId
                    text: row.modelData.title
                    indent: row.pageRow ? 0 : HyTokens.spaceSm
                    selected: root.context.activePageId === row.modelData.pageId
                        && (row.pageRow ? (root.context.selection.identityKind === "none" || !row.open)
                            : root.context.selection.selectedWidgetIds.includes(row.modelData.itemId))
                    Accessible.role: Accessible.TreeItem
                    Accessible.name: row.modelData.title
                    Accessible.description: row.pageRow ? "工程画面" : "画面内图元"
                    HoverHandler { id: infoHover }
                    ToolTip.visible: infoHover.hovered
                    ToolTip.delay: 500
                    ToolTip.text: row.pageRow ? "画面标识：" + row.modelData.pageId
                        : "图元标识：" + row.modelData.itemId + "\n类型：" + row.modelData.type
                    onClicked: root.context.activateResource(row.modelData)
                }
            }
            Label {
                anchors.centerIn: parent
                width: parent.width
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                visible: list.count === 0
                text: root.filter ? "没有匹配的资源" : (root.context.hasAuthority ? "本工程尚无资源" : "打开工程后查看资源")
                color: HyTokens.textSecondary
            }
        }
    }
}
