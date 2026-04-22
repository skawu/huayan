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
                { key: "project", shortLabel: "工", label: "工程" },
                { key: "library", shortLabel: "库", label: "组件库" },
                { key: "layers", shortLabel: "层", label: "图层" },
                { key: "resources", shortLabel: "资", label: "资源" },
                { key: "outline", shortLabel: "纲", label: "结构" },
                { key: "preview", shortLabel: "预", label: "预览" }
            ]

            delegate: Rectangle {
                id: sideNavItem
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 42
                radius: 10
                color: root.activeSection === modelData.key ? Qt.darker(root.accentSoftColor, 1.03) : "transparent"
                border.width: 1
                border.color: root.activeSection === modelData.key ? root.accentColor : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: sideNavItem.modelData.shortLabel
                    color: root.activeSection === sideNavItem.modelData.key ? root.accentColor : root.mutedInkColor
                    font.pixelSize: 14
                    font.bold: true
                    font.family: root.headingFontFamily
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
