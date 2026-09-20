pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
ToolBar {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    property string currentProjectName: ""
    property string currentProjectFile: ""
    property string currentPageTitle: ""
    property bool projectDirty: false
    property bool canUndo: false
    property bool canRedo: false
    property bool modeOnline: false
    property int themeIndex: 0
    property bool leftPanelVisible: true
    property bool rightPanelVisible: true
    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.pageSurfaceRaised
    property color panelSoftColor: tokens.colorBgPanelAlt
    property color borderColor: tokens.pageSurfacePanelRaised
    property color highlightColor: tokens.pageAccentPrimary
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    signal newProjectRequested()
    signal openProjectRequested()
    signal saveProjectRequested()
    signal exportProjectRequested()
    signal runProjectRequested()
    signal themeSelectionChanged(int index)
    signal toggleLeftPanelRequested()
    signal toggleRightPanelRequested()
    signal undoRequested()
    signal redoRequested()
    signal toggleModeRequested()

    padding: 0
    implicitHeight: 88

    background: Rectangle {
        color: Qt.darker(root.panelColor, 1.18)
        border.width: 1
        border.color: root.borderColor
    }

    component HeaderButton: Button {
        id: headerBtn
        implicitHeight: 48
        implicitWidth: 58
        padding: 0

        property string iconSource: ""
        property string iconFallback: "□"

        contentItem: ColumnLayout {
            spacing: 2
            anchors.fill: parent

            Item {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                Layout.fillHeight: true

                Image {
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    source: headerBtn.iconSource
                    visible: headerBtn.iconSource.length > 0
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }

                Text {
                    anchors.centerIn: parent
                    text: headerBtn.iconFallback
                    color: headerBtn.down ? tokens.pageSurfaceDeep : (headerBtn.enabled ? root.highlightColor : root.mutedInkColor)
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.pixelSize: 17
                    font.family: root.bodyFontFamily
                    font.bold: true
                    visible: headerBtn.iconSource.length === 0
                }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: headerBtn.text
                color: headerBtn.down ? tokens.pageSurfaceDeep : (headerBtn.enabled ? tokens.pageTextPrimary : root.mutedInkColor)
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                font.bold: true
            }
        }

        background: Rectangle {
            radius: 4
            color: headerBtn.down ? root.highlightColor
                : headerBtn.hovered ? Qt.lighter(root.panelSoftColor, 1.08)
                : "transparent"
            border.width: headerBtn.hovered || headerBtn.down ? 1 : 0
            border.color: headerBtn.down ? Qt.lighter(root.highlightColor, 1.15) : root.borderColor
        }
    }

    component MenuItemLabel: Label {
        color: root.inkColor
        font.pixelSize: 12
        font.family: root.bodyFontFamily
        padding: 0
    }

    component HeaderComboBox: ComboBox {
        id: headerCombo
        implicitHeight: 30

        delegate: ItemDelegate {
            id: comboDelegate
            required property var modelData
            width: headerCombo.width
            contentItem: Text {
                text: comboDelegate.modelData
                color: root.inkColor
                font.pixelSize: 12
                font.family: root.bodyFontFamily
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: comboDelegate.highlighted ? root.panelSoftColor : root.panelColor
            }
        }

        contentItem: Text {
            leftPadding: 12
            rightPadding: 28
            text: headerCombo.displayText
            color: root.inkColor
            font.pixelSize: 12
            font.family: root.bodyFontFamily
            verticalAlignment: Text.AlignVCenter
        }

        indicator: Canvas {
            x: headerCombo.width - width - 12
            y: headerCombo.topPadding + (headerCombo.availableHeight - height) / 2
            width: 10
            height: 6
            contextType: "2d"
            onPaint: {
                context.reset()
                context.moveTo(0, 0)
                context.lineTo(width, 0)
                context.lineTo(width / 2, height)
                context.closePath()
                context.fillStyle = root.highlightColor
                context.fill()
            }
        }

        background: Rectangle {
            radius: 4
            color: root.panelColor
            border.width: 1
            border.color: root.borderColor
        }

        popup: Popup {
            y: headerCombo.height + 4
            width: headerCombo.width
            padding: 4
            background: Rectangle {
                radius: 8
                color: root.panelAltColor
                border.width: 1
                border.color: root.borderColor
            }
            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: headerCombo.popup.visible ? headerCombo.delegateModel : null
                currentIndex: headerCombo.highlightedIndex
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 28
            color: Qt.darker(root.panelColor, 1.28)
            border.width: 1
            border.color: root.borderColor

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 18

                Label {
                    text: "Huayan Designer"
                    color: root.inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                MenuItemLabel { text: "文件(F)" }
                MenuItemLabel { text: "编辑(E)" }
                MenuItemLabel { text: "视图(V)" }
                MenuItemLabel { text: "工程(P)" }
                MenuItemLabel { text: "运行(R)" }
                MenuItemLabel { text: "发布(B)" }
                MenuItemLabel { text: "工具(T)" }
                MenuItemLabel { text: "帮助(H)" }

                Item { Layout.fillWidth: true }

                Rectangle {
                    radius: 10
                    color: root.modeOnline ? tokens.pageSurfaceRaised : tokens.colorBorderSoft
                    border.width: 1
                    border.color: root.modeOnline ? root.accentColor : root.borderColor
                    implicitHeight: 20
                    implicitWidth: root.modeOnline ? 96 : 84

                    Text {
                        anchors.centerIn: parent
                        text: root.modeOnline ? "在线模式" : "离线设计"
                        color: root.modeOnline ? tokens.pageSuccessSoft : root.mutedInkColor
                        font.pixelSize: 10
                        font.family: root.bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.toggleModeRequested()
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Qt.darker(root.panelColor, 1.1)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 4

                HeaderButton { text: "新建"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-new.svg"; iconFallback: "□"; onClicked: root.newProjectRequested() }
                HeaderButton { text: "打开"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-open.svg"; iconFallback: "▣"; onClicked: root.openProjectRequested() }
                HeaderButton { text: "保存"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-save.svg"; iconFallback: "▤"; onClicked: root.saveProjectRequested() }
                HeaderButton { text: "另存为"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-save.svg"; iconFallback: "▧"; implicitWidth: 68; onClicked: root.exportProjectRequested() }

                Rectangle { implicitWidth: 1; implicitHeight: 42; color: root.borderColor; Layout.leftMargin: 4; Layout.rightMargin: 4 }

                HeaderButton { text: "撤销"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-undo.svg"; iconFallback: "↶"; enabled: root.canUndo; onClicked: root.undoRequested() }
                HeaderButton { text: "重做"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-redo.svg"; iconFallback: "↷"; enabled: root.canRedo; onClicked: root.redoRequested() }
                HeaderButton { text: "运行"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-run.svg"; iconFallback: "▶"; onClicked: root.runProjectRequested() }
                HeaderButton { text: "模拟"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-simulate.svg"; iconFallback: "▣"; onClicked: root.runProjectRequested() }
                HeaderButton { text: "停止"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-stop.svg"; iconFallback: "■"; enabled: false }
                HeaderButton { text: "发布"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-publish.svg"; iconFallback: "⇧"; onClicked: root.exportProjectRequested() }

                Rectangle { implicitWidth: 1; implicitHeight: 42; color: root.borderColor; Layout.leftMargin: 4; Layout.rightMargin: 4 }

                HeaderButton { text: "对齐"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-align.svg"; iconFallback: "┆"; enabled: false }
                HeaderButton { text: "分布"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-distribute.svg"; iconFallback: "⇔"; enabled: false }
                HeaderButton { text: "置顶"; iconFallback: "↑"; enabled: false }
                HeaderButton { text: "置底"; iconFallback: "↓"; enabled: false }
                HeaderButton { text: "组合"; iconFallback: "▦"; enabled: false }
                HeaderButton { text: "拆分"; iconFallback: "▥"; enabled: false }

                Item { Layout.fillWidth: true }

                Rectangle {
                    radius: 4
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor
                    implicitHeight: 30
                    implicitWidth: 120
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 8
                        Label { text: "100%"; color: root.inkColor; font.pixelSize: 12; font.family: root.bodyFontFamily; Layout.fillWidth: true }
                        Label { text: "⌄"; color: root.highlightColor; font.pixelSize: 12; font.family: root.bodyFontFamily }
                    }
                }

                HeaderButton { text: "适应窗口"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-zoom.svg"; iconFallback: "⛶"; implicitWidth: 74; enabled: false }
                HeaderButton { text: "实际大小"; iconSource: "qrc:/assets/primitives/icons/toolbar/toolbar-zoom.svg"; iconFallback: "□"; implicitWidth: 74; enabled: false }

                HeaderComboBox {
                    id: themeComboBox
                    implicitWidth: 90
                    model: ["深色工业", "控制室", "石板"]
                    currentIndex: root.themeIndex
                    onActivated: function(index) { root.themeSelectionChanged(index) }
                }

                HeaderButton {
                    text: root.leftPanelVisible ? "隐藏左栏" : "显示左栏"
                    iconFallback: "◧"
                    implicitWidth: 72
                    onClicked: root.toggleLeftPanelRequested()
                }
                HeaderButton {
                    text: root.rightPanelVisible ? "隐藏右栏" : "显示右栏"
                    iconFallback: "◨"
                    implicitWidth: 72
                    onClicked: root.toggleRightPanelRequested()
                }
            }
        }
    }
}