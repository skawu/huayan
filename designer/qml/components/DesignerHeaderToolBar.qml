pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ToolBar {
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
    property color panelColor: "#0d1d2b"
    property color panelAltColor: "#132332"
    property color panelSoftColor: "#153a54"
    property color borderColor: "#214767"
    property color highlightColor: "#2dc6ff"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property string headingFontFamily: "Bahnschrift"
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
    implicitHeight: 52

    background: Rectangle {
        color: Qt.darker(root.panelColor, 1.12)
        border.width: 1
        border.color: root.borderColor
    }

    component HeaderButton: Button {
        id: headerBtn
        implicitHeight: 34
        implicitWidth: 96
        padding: 0

        contentItem: Text {
            text: headerBtn.text
            color: headerBtn.down ? "#08111b" : "#dbe6f3"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: headerBtn.down ? root.highlightColor
                : headerBtn.hovered ? Qt.lighter(root.panelSoftColor, 1.08)
                : root.panelColor
            border.width: 1
            border.color: headerBtn.down ? Qt.lighter(root.highlightColor, 1.15) : root.borderColor
        }
    }

    component HeaderComboBox: ComboBox {
        id: headerCombo
        implicitHeight: 38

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
            radius: 10
            color: root.panelColor
            border.width: 1
            border.color: root.borderColor
        }

        popup: Popup {
            y: headerCombo.height + 4
            width: headerCombo.width
            padding: 4
            background: Rectangle {
                radius: 12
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

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 6

        HeaderButton { text: "新建"; implicitWidth: 62; onClicked: root.newProjectRequested() }
        HeaderButton { text: "打开"; implicitWidth: 62; onClicked: root.openProjectRequested() }
        HeaderButton { text: "保存"; implicitWidth: 62; onClicked: root.saveProjectRequested() }
        HeaderButton { text: "导出"; implicitWidth: 56; onClicked: root.exportProjectRequested() }
        HeaderButton { text: "运行"; implicitWidth: 62; onClicked: root.runProjectRequested() }

        HeaderButton {
            text: root.modeOnline ? "在线" : "离线"
            implicitWidth: 56
            onClicked: root.toggleModeRequested()
        }

        HeaderButton { text: "撤销"; implicitWidth: 56; enabled: root.canUndo; onClicked: root.undoRequested() }
        HeaderButton { text: "重做"; implicitWidth: 56; enabled: root.canRedo; onClicked: root.redoRequested() }

        Rectangle {
            implicitWidth: 1
            implicitHeight: 24
            color: root.borderColor
        }

        Label {
            text: root.projectDirty ? (root.currentProjectName + " *") : root.currentProjectName
            color: root.inkColor
            font.pixelSize: 13
            font.bold: true
            font.family: root.headingFontFamily
        }

        Label {
            text: root.currentProjectFile.length > 0 ? root.currentProjectFile : "未保存工程"
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.bodyFontFamily
            elide: Text.ElideMiddle
            Layout.preferredWidth: 240
        }

        Rectangle {
            radius: 10
            color: root.panelAltColor
            border.width: 1
            border.color: root.borderColor
            implicitHeight: 28
            implicitWidth: 138

            Text {
                anchors.centerIn: parent
                text: "页面  " + root.currentPageTitle
                color: root.inkColor
                font.pixelSize: 11
                font.family: root.bodyFontFamily
            }
        }

        Item { Layout.fillWidth: true }

        HeaderComboBox {
            id: themeComboBox
            implicitWidth: 134
            model: ["海域", "控制室", "石板"]
            currentIndex: root.themeIndex
            onActivated: function(index) { root.themeSelectionChanged(index) }
        }

        HeaderButton {
            text: root.leftPanelVisible ? "隐藏左栏" : "显示左栏"
            implicitWidth: 96
            onClicked: root.toggleLeftPanelRequested()
        }
        HeaderButton {
            text: root.rightPanelVisible ? "隐藏右栏" : "显示右栏"
            implicitWidth: 96
            onClicked: root.toggleRightPanelRequested()
        }
    }
}
