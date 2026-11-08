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
    property bool bottomPanelVisible: false
    property int canvasZoom: 100
    // 当前参与批量操作的图元数量（0=无选择；≥1 可对齐；≥3 可分布）。
    property int selectionCount: 0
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

    Layout.fillWidth: true
    radius: tokens.radiusMd
    color: panelColor
    border.width: tokens.borderThin
    border.color: borderColor
    implicitHeight: 48

    component CanvasToolButton: Button {
        id: toolButton
        implicitHeight: 32
        padding: 0

        contentItem: Text {
            text: toolButton.text
            color: toolButton.enabled ? root.inkColor : root.mutedInkColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: tokens.fontXs
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: tokens.radiusSm
            color: toolButton.hovered ? Qt.lighter(root.panelAltColor, 1.05) : root.panelColor
            border.width: tokens.borderThin
            border.color: toolButton.enabled ? root.borderColor : Qt.darker(root.borderColor, 1.2)
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: tokens.spaceMd
        anchors.rightMargin: tokens.spaceMd
        spacing: tokens.spaceSm

        Label { text: root.currentPageTitle; color: root.inkColor; font.pixelSize: tokens.fontLg; font.bold: true; font.family: root.headingFontFamily }
        Label { text: root.currentPageTemplateLabel; color: root.accentColor; font.pixelSize: tokens.fontXs; font.family: root.monoFontFamily }
        // 只显示用户可读的选中对象名称；不再拼 "Editing" 或暴露 undefined / 内部类型名。
        Label {
            text: root.selectedItemNodeLabel.length > 0 ? ("正在编辑：" + root.selectedItemNodeLabel) : "画布工作区"
            color: root.mutedInkColor
            font.pixelSize: tokens.fontXs
            font.family: root.bodyFontFamily
        }
        Item { Layout.fillWidth: true }

        CanvasToolButton { text: "插入"; enabled: root.selectedLibraryActive; onClicked: root.insertRequested() }
        CanvasToolButton { text: root.currentTool === "select" ? "选择" : "平移"; onClicked: root.toggleToolRequested() }
        CanvasToolButton { text: "适应"; implicitWidth: 48; onClicked: root.fitCanvasRequested() }
        CanvasToolButton { text: "复位"; implicitWidth: 48; onClicked: root.resetCanvasRequested() }
        CanvasToolButton { text: "面板"; implicitWidth: 48; checkable: true; checked: root.bottomPanelVisible; onClicked: root.toggleBottomPanelRequested() }
        CanvasToolButton { text: "-"; implicitWidth: 34; onClicked: root.zoomOutRequested() }

        Rectangle {
            implicitWidth: 64
            implicitHeight: 32
            radius: tokens.radiusSm
            color: root.panelAltColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            Text { anchors.centerIn: parent; text: root.canvasZoom + "%"; color: root.inkColor; font.pixelSize: tokens.fontSm; font.family: root.bodyFontFamily }
        }

        CanvasToolButton { text: "+"; implicitWidth: 34; onClicked: root.zoomInRequested() }
        CanvasToolButton {
            text: "对齐"
            implicitWidth: 52
            enabled: root.selectionCount >= 1
            onClicked: alignMenu.popup()
        }
        CanvasToolButton { text: "置顶"; implicitWidth: 52; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.bringToFrontRequested() }
        CanvasToolButton { text: "置底"; implicitWidth: 52; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.sendToBackRequested() }
        CanvasToolButton { text: "复制"; implicitWidth: 52; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.duplicateRequested() }
        CanvasToolButton { text: "删除"; implicitWidth: 52; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.deleteRequested() }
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
