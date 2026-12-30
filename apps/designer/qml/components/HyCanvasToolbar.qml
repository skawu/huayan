pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../../../common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property string selectedItemNodeLabel: ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    property bool dockAvailable: false
    property bool dockOpen: false
    property bool bottomPanelVisible: false
    property int canvasZoom: 100
    // 当前参与批量操作的图元数量（0=无选择；≥1 可对齐；≥3 可分布）。
    property int selectionCount: 0
    // 当前画布可选图元总数：全选只要求「多选模式 + 有可选对象」，
    // 不依赖先选中一个（刚进入多选时 selectionCount=0，原条件会让全选无法使用）。
    property int selectableCount: 0
    property bool multiSelect: false
    property bool canUndo: false
    property bool canRedo: false
    property bool canDeleteSelection: false
    readonly property bool wideTools: width >= 820
    readonly property bool compactTools: width < 480
    readonly property bool singleWidgetEdit: selectionCount === 1 && !multiSelect
    property var tokens: SharedTokens.HySharedDesignTokens
    property color panelColor: HyTokens.surfacePanel
    property color panelAltColor: HyTokens.surfacePanelAlt
    property color borderColor: HyTokens.borderSubtle
    property color inkColor: HyTokens.textPrimary
    property color mutedInkColor: HyTokens.textSecondary
    property color accentColor: HyTokens.brandPrimary
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"

    signal insertRequested()
    signal toggleDockRequested()
    signal toggleToolRequested()
    signal fitCanvasRequested()
    signal resetCanvasRequested()
    signal toggleBottomPanelRequested()
    signal zoomOutRequested()
    signal zoomInRequested()
    signal bringToFrontRequested()
    signal sendToBackRequested()
    signal duplicateRequested()
    signal deleteRequested()
    // 批量排版：对齐（left/hcenter/right/top/vcenter/bottom）与分布（h/v）。
    signal alignRequested(string mode)
    signal distributeRequested(string axis)
    signal undoRequested()
    signal redoRequested()
    signal toggleMultiSelectRequested()
    signal selectAllRequested()
    signal clearSelectionRequested()
    signal deleteSelectedRequested()
    // 层级组合：把当前多选成员标为同一组，或拆散已选组（Kit 落位生组也可用）。
    signal groupRequested()
    signal ungroupRequested()
    // 工艺连接：把当前选中图元作为连接起点。
    signal connectRequested()

    Layout.fillWidth: true
    radius: tokens.radiusMd
    color: panelColor
    border.width: tokens.borderThin
    border.color: borderColor
    implicitHeight: 48

    component CanvasToolButton: Button {
        id: toolButton
        implicitHeight: 32
        implicitWidth: Math.max(44, contentItem.implicitWidth + 16)
        padding: 0
        property bool activeTool: false
        ToolTip.visible: hovered && toolButton.toolTipText.length > 0
        ToolTip.text: toolButton.toolTipText
        property string toolTipText: ""

        contentItem: Text {
            text: toolButton.text
            color: HyTokens.selectedForeground(toolButton.activeTool, toolButton.enabled ? root.inkColor : root.mutedInkColor)
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: tokens.fontXs
            font.family: root.bodyFontFamily
            font.weight: HyTokens.fontWeightControl
        }

        background: Rectangle {
            radius: tokens.radiusSm
            color: toolButton.activeTool ? HyTokens.selectionBackground
                   : toolButton.hovered ? root.panelAltColor : root.panelColor
            border.width: toolButton.activeFocus ? HyTokens.focusRingWidth : tokens.borderThin
            border.color: toolButton.activeFocus || toolButton.activeTool ? root.accentColor
                          : toolButton.enabled ? root.borderColor
                          : Qt.darker(root.borderColor, 1.2)
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: tokens.spaceMd
        anchors.rightMargin: tokens.spaceMd
        spacing: tokens.spaceSm

        // Keep one bounded context label; the editor tab already shows the page.
        // Long page names must not push commands out of the viewport.
        Label {
            visible: root.width >= 1180
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.preferredWidth: 180
            Layout.maximumWidth: 240
            elide: Text.ElideRight
            text: root.selectedItemNodeLabel.length > 0
                ? root.selectedItemNodeLabel : root.currentPageTitle
            color: root.inkColor
            font.pixelSize: tokens.fontSm
            font.family: root.bodyFontFamily
        }

        CanvasToolButton { visible: !root.compactTools; text: "撤销"; implicitWidth: 44; enabled: root.canUndo; onClicked: root.undoRequested() }
        CanvasToolButton { visible: !root.compactTools; text: "重做"; implicitWidth: 44; enabled: root.canRedo; onClicked: root.redoRequested() }
        CanvasToolButton { text: "插入"; enabled: root.selectedLibraryActive; onClicked: root.insertRequested() }
        CanvasToolButton {
            objectName: "canvasToggleAssetDock"
            visible: root.dockAvailable && root.width >= 620
            enabled: root.dockAvailable
            text: "资产"
            activeTool: root.dockOpen
            toolTipText: root.dockOpen ? "关闭固定资产工具箱" : "打开固定资产工具箱"
            onClicked: root.toggleDockRequested()
        }
        CanvasToolButton {
            text: root.currentTool === "select" ? "选择" : "平移"
            toolTipText: root.currentTool === "select"
                         ? "当前为选择工具；点击切换到平移画布"
                         : "当前为平移工具；点击切换到选择对象"
            activeTool: true
            implicitWidth: 48
            onClicked: root.toggleToolRequested()
        }
        CanvasToolButton {
            visible: !root.compactTools
            text: root.multiSelect ? "退出多选" : "多选"
            implicitWidth: root.multiSelect ? 68 : 44
            activeTool: root.multiSelect
            onClicked: root.toggleMultiSelectRequested()
        }
        CanvasToolButton { text: "适应"; implicitWidth: 44; onClicked: root.fitCanvasRequested() }
        CanvasToolButton {
            text: "更多 ▾"
            implicitWidth: 60
            onClicked: moreMenu.popup()
        }
        Item { Layout.fillWidth: true }
        CanvasToolButton {
            visible: root.wideTools
            text: "全选"; implicitWidth: 44
            enabled: root.multiSelect && root.selectableCount > 0
            onClicked: root.selectAllRequested()
        }
        CanvasToolButton {
            visible: root.wideTools
            text: "删除"; implicitWidth: 44
            enabled: root.canDeleteSelection
            onClicked: root.deleteSelectedRequested()
        }
        CanvasToolButton {
            visible: root.wideTools
            text: "-"; implicitWidth: 30
            onClicked: root.zoomOutRequested()
        }
        Rectangle {
            visible: root.wideTools
            implicitWidth: 52
            implicitHeight: 32
            radius: tokens.radiusSm
            color: root.panelAltColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            Text { anchors.centerIn: parent; text: root.canvasZoom + "%"; color: root.inkColor; font.pixelSize: tokens.fontSm; font.family: root.bodyFontFamily }
        }
        CanvasToolButton {
            visible: root.wideTools
            text: "+"; implicitWidth: 30
            onClicked: root.zoomInRequested()
        }
        Label {
            visible: !root.wideTools && root.width >= 340
            text: root.canvasZoom + "%"
            Accessible.name: "画布缩放 " + text
            color: root.mutedInkColor
            font.family: root.monoFontFamily
            font.pixelSize: HyTokens.fontSizeCaption
        }
        Label {
            visible: root.selectionCount > 0 && root.width >= 900
            text: "已选 " + root.selectionCount
            color: root.mutedInkColor
            font.family: root.bodyFontFamily
            font.pixelSize: tokens.fontXs
        }
        CanvasToolButton {
            visible: root.width >= 560
            text: "对齐"
            implicitWidth: 48
            enabled: root.selectionCount >= 1
            onClicked: alignMenu.popup()
        }
    }

    Menu {
        id: moreMenu
        objectName: "canvasMoreMenu"
        MenuItem {
            visible: root.dockAvailable && root.width < 620
            text: root.dockOpen ? "关闭资产工具箱" : "打开资产工具箱"
            onTriggered: root.toggleDockRequested()
        }
        MenuItem { text: "撤销"; enabled: root.canUndo; onTriggered: root.undoRequested() }
        MenuItem { text: "重做"; enabled: root.canRedo; onTriggered: root.redoRequested() }
        MenuItem {
            text: root.multiSelect ? "退出多选" : "进入多选"
            onTriggered: root.toggleMultiSelectRequested()
        }
        MenuItem {
            text: "对齐与分布"
            enabled: root.selectionCount > 0
            onTriggered: Qt.callLater(function() { alignMenu.popup() })
        }
        MenuSeparator { }
        MenuItem {
            text: "置顶"
            enabled: root.singleWidgetEdit
            onTriggered: root.bringToFrontRequested()
        }
        MenuItem {
            text: "置底"
            enabled: root.singleWidgetEdit
            onTriggered: root.sendToBackRequested()
        }
        MenuItem {
            text: "组合所选"
            enabled: root.multiSelect && root.selectionCount >= 2
            onTriggered: root.groupRequested()
        }
        MenuItem {
            text: "拆散组合"
            enabled: root.selectionCount >= 1
            onTriggered: root.ungroupRequested()
        }
        MenuItem {
            text: "连接图元（选起点后点目标）"
            enabled: root.selectionCount === 1
            onTriggered: root.connectRequested()
        }
        MenuItem {
            text: "全选"
            enabled: root.multiSelect && root.selectableCount > 0
            onTriggered: root.selectAllRequested()
        }
        MenuItem {
            text: "清空选择"
            enabled: root.selectionCount > 0
            onTriggered: root.clearSelectionRequested()
        }
        MenuSeparator { }
        MenuItem { text: "缩小"; onTriggered: root.zoomOutRequested() }
        MenuItem { text: "放大"; onTriggered: root.zoomInRequested() }
        MenuItem { text: "复位视图"; onTriggered: root.resetCanvasRequested() }
        MenuItem {
            text: root.bottomPanelVisible ? "隐藏底部面板" : "显示底部面板"
            onTriggered: root.toggleBottomPanelRequested()
        }
        MenuSeparator { }
        MenuItem {
            text: "复制 / 再制"
            enabled: root.singleWidgetEdit
            onTriggered: root.duplicateRequested()
        }
        MenuItem {
            text: "删除所选"
            enabled: root.canDeleteSelection
            onTriggered: root.deleteSelectedRequested()
        }
    }

    // 对齐/分布菜单：Popup 作为根节点子项（不放入 Layout，避免布局/父子关系问题）。
    Menu {
        id: alignMenu
        objectName: "canvasAlignMenu"
        MenuItem { text: "左对齐"; onTriggered: root.alignRequested("left") }
        MenuItem { text: "水平居中"; onTriggered: root.alignRequested("hcenter") }
        MenuItem { text: "右对齐"; onTriggered: root.alignRequested("right") }
        MenuItem { text: "顶对齐"; onTriggered: root.alignRequested("top") }
        MenuItem { text: "垂直居中"; onTriggered: root.alignRequested("vcenter") }
        MenuItem { text: "底对齐"; onTriggered: root.alignRequested("bottom") }
        MenuSeparator { }
        MenuItem { text: "水平等间距"; enabled: root.selectionCount >= 3; onTriggered: root.distributeRequested("h") }
        MenuItem { text: "垂直等间距"; enabled: root.selectionCount >= 3; onTriggered: root.distributeRequested("v") }
    }
}
