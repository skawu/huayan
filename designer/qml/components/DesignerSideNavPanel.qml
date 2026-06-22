pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string activeSection: "project"
    property bool panelExpanded: true
    property bool modeOnline: false
    property color accentColor: "#20c997"
    property color accentSoftColor: "#14362e"
    property color panelColor: "#101a26"
    property color borderColor: "#23425f"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property string headingFontFamily: "Bahnschrift"

    signal sectionSelected(string sectionKey)
    signal togglePanelRequested()
    signal deployRequested()

    color: Qt.darker(panelColor, 1.1)
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        /// ── Offline section ──
        Repeater {
            model: [
                { key: "project", label: "工程管理", icon: "▣", online: false },
                { key: "library", label: "组件库", icon: "◉", online: false },
                { key: "deviceModel", label: "设备模型", icon: "◈", online: false },
                { key: "fbEditor", label: "FB 编辑器", icon: "◈", online: false },
                { key: "layers", label: "图层管理", icon: "◈", online: false },
                { key: "resources", label: "资源管理", icon: "◎", online: false },
                { key: "outline", label: "页面结构", icon: "▤", online: false },
                { key: "preview", label: "预览模式", icon: "▥", online: false },
                { key: "components", label: "组件库", icon: "✦", online: false }
            ]

            delegate: Rectangle {
                id: sideNavItem
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 44
                visible: !modelData.online || root.modeOnline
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

        /// ── Online section separator ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: root.borderColor
            visible: root.modeOnline
        }

        /// ── Online section ──
        Repeater {
            model: [
                { key: "connection", label: "连接管理", icon: "⚡", online: true },
                { key: "runtime",    label: "运行时状态", icon: "⬤", online: true },
                { key: "datasource", label: "数据源配置", icon: "◉", online: true }
            ]

            delegate: Rectangle {
                id: onlineNavItem
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 44
                visible: root.modeOnline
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
                        text: onlineNavItem.modelData.icon
                        color: root.activeSection === onlineNavItem.modelData.key ? root.accentColor : "#20c997"
                        font.pixelSize: 16
                        font.bold: true
                    }

                    Text {
                        text: onlineNavItem.modelData.label
                        color: root.activeSection === onlineNavItem.modelData.key ? root.accentColor : "#20c997"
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
                        root.sectionSelected(onlineNavItem.modelData.key)
                    }
                }
            }
        }

        /// ── Deploy button (online mode only) ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            visible: root.modeOnline
            radius: 10
            color: Qt.darker("#20c997", 1.4)
            border.width: 1
            border.color: "#20c997"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Text {
                    text: "►"
                    color: "#20c997"
                    font.pixelSize: 16
                    font.bold: true
                }

                Text {
                    text: "部署项目"
                    color: "#20c997"
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.deployRequested()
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
