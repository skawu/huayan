pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string activeSection: "project"
    property bool panelExpanded: true
    property color accentColor: "#20c997"
    property color accentSoftColor: "#14362e"
    property color panelColor: "#101a26"
    property color borderColor: "#23425f"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property string headingFontFamily: "Bahnschrift"

    signal sectionSelected(string sectionKey)
    signal togglePanelRequested()

    color: Qt.darker(panelColor, 1.1)
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        Repeater {
            model: [
                { key: "project", label: "工程管理", icon: "▣" },
                { key: "library", label: "组件库", icon: "◉" },
                { key: "deviceModel", label: "设备模型", icon: "◈" },
                { key: "fbEditor", label: "FB 编辑器", icon: "◈" },
                { key: "layers", label: "图层管理", icon: "◈" },
                { key: "resources", label: "资源管理", icon: "◎" },
                { key: "outline", label: "页面结构", icon: "▤" },
                { key: "preview", label: "预览模式", icon: "▥" }
            ]

            delegate: Rectangle {
                id: sideNavItem
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 44
                radius: 10
                color: root.activeSection === modelData.key ? Qt.darker(root.accentSoftColor, 1.03) : "transparent"
                border.width: 1
                border.color: root.activeSection === modelData.key ? root.accentColor : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    Text {
                        text: sideNavItem.modelData.icon
                        color: root.activeSection === sideNavItem.modelData.key ? root.accentColor : root.mutedInkColor
                        font.pixelSize: 16
                        font.bold: true
                    }

                    Text {
                        text: sideNavItem.modelData.label
                        color: root.activeSection === sideNavItem.modelData.key ? root.accentColor : root.mutedInkColor
                        font.pixelSize: 12
                        font.family: root.headingFontFamily
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignLeft
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        root.sectionSelected(sideNavItem.modelData.key)
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 42
            radius: 10
            color: "transparent"
            border.width: 1
            border.color: root.borderColor

            Text {
                anchors.centerIn: parent
                text: root.panelExpanded ? "<" : ">"
                color: root.mutedInkColor
                font.pixelSize: 14
                font.bold: true
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.togglePanelRequested()
            }
        }
    }
}
