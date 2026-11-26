pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: treePanel
    Layout.preferredWidth: 280
    Layout.fillHeight: true
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    property int selectedIndex: 2

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm

        Label {
            text: "对象层级"
            color: HyTokens.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: 250
            clip: true
            model: ListModel {
                ListElement { text: "总览画面"; level: 0; active: false }
                ListElement { text: "系统状态面板"; level: 1; active: false }
                ListElement { text: "1#皮带机图元"; level: 1; active: true }
                ListElement { text: "运行状态灯"; level: 2; active: false }
                ListElement { text: "带速文本"; level: 2; active: false }
                ListElement { text: "控制按钮组"; level: 2; active: false }
                ListElement { text: "2#皮带机图元"; level: 1; active: false }
                ListElement { text: "报警列表"; level: 1; active: false }
            }

            delegate: Rectangle {
                id: treeItem
                required property var model
                required property int index
                width: ListView.view.width
                implicitHeight: 28
                radius: HyTokens.radiusSm
                color: model.active
                    ? HyTokens.surfacePanelSoft
                    : (itemHover.hovered ? Qt.lighter(HyTokens.surfacePanel, 1.08) : "transparent")
                border.width: model.active ? 1 : 0
                border.color: HyTokens.brandPrimaryHover
                Behavior on color { ColorAnimation { duration: 100 } }

                HoverHandler { id: itemHover }

                Text {
                    x: 8 + model.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (model.level === 0 ? "▸ " : "  └ ") + model.text
                    color: model.active ? HyTokens.textPrimary : HyTokens.textSecondary
                    font.pixelSize: 12
                    font.bold: model.active
                    font.family: HyTokens.fontFamily
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        for (var i = 0; i < treePanel.ListView.view.model.count; ++i)
                            treePanel.ListView.view.model.setProperty(i, "active", false);
                        treePanel.ListView.view.model.setProperty(index, "active", true);
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                width: 6
                policy: ScrollBar.AsNeeded
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.borderSubtle

            Text {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                text: "对象摘要\n类型：HyIndustrialConveyorSegment\n模型：皮带机模型\n实例：Belt101\n绑定：5 条\n动作：3 条"
                color: HyTokens.textSecondary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }
}
