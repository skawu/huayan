pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property string activeSection: "project"
    property bool panelExpanded: true
    property bool modeOnline: false
    property color accentColor: tokens.pageAccentStrong
    property color accentSoftColor: tokens.colorBgPanelAlt
    property color panelColor: tokens.colorBgBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property string headingFontFamily: "Segoe UI"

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
                { key: "project", label: "工程管理", icon: "qrc:/assets/primitives/icons/project-tree/project-tree-project.svg", online: false },
                { key: "library", label: "组件库", icon: "qrc:/assets/primitives/icons/asset/asset-component.svg", online: false },
                { key: "deviceModel", label: "设备模型", icon: "qrc:/assets/primitives/icons/project-tree/project-tree-device-model.svg", online: false },
                { key: "fbEditor", label: "FB 编辑器", icon: "qrc:/assets/primitives/icons/binding/binding-action.svg", online: false },
                { key: "layers", label: "图层管理", icon: "qrc:/assets/primitives/icons/editor/editor-layers.svg", online: false },
                { key: "resources", label: "资源管理", icon: "qrc:/assets/primitives/icons/asset/asset-primitive.svg", online: false },
                { key: "outline", label: "页面结构", icon: "qrc:/assets/primitives/icons/project-tree/project-tree-page.svg", online: false },
                { key: "preview", label: "预览模式", icon: "qrc:/assets/primitives/icons/dashboard/dashboard-gauge.svg", online: false },
                { key: "components", label: "组件库", icon: "qrc:/assets/primitives/icons/asset/asset-kit.svg", online: false }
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

                    Item {
                        implicitWidth: 20
                        implicitHeight: 20

                        Image {
                            anchors.fill: parent
                            source: sideNavItem.modelData.icon.startsWith("qrc:") ? sideNavItem.modelData.icon : ""
                            visible: sideNavItem.modelData.icon.startsWith("qrc:")
                            fillMode: Image.PreserveAspectFit
                        }

                        Text {
                            anchors.fill: parent
                            text: sideNavItem.modelData.icon.startsWith("qrc:") ? "" : sideNavItem.modelData.icon
                            visible: !sideNavItem.modelData.icon.startsWith("qrc:")
                            color: root.activeSection === sideNavItem.modelData.key ? root.accentColor : root.mutedInkColor
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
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
                { key: "connection", label: "连接管理", icon: "qrc:/assets/primitives/icons/status/status-online.svg", online: true },
                { key: "runtime",    label: "运行时状态", icon: "qrc:/assets/primitives/icons/dashboard/dashboard-gauge.svg", online: true },
                { key: "datasource", label: "数据源配置", icon: "qrc:/assets/primitives/icons/generic/icon-data-flow.svg", online: true }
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

                    Item {
                        implicitWidth: 20
                        implicitHeight: 20

                        Image {
                            anchors.fill: parent
                            source: onlineNavItem.modelData.icon.startsWith("qrc:") ? onlineNavItem.modelData.icon : ""
                            visible: onlineNavItem.modelData.icon.startsWith("qrc:")
                            fillMode: Image.PreserveAspectFit
                        }

                        Text {
                            anchors.fill: parent
                            text: onlineNavItem.modelData.icon.startsWith("qrc:") ? "" : onlineNavItem.modelData.icon
                            visible: !onlineNavItem.modelData.icon.startsWith("qrc:")
                            color: root.activeSection === onlineNavItem.modelData.key ? root.accentColor : tokens.pageAccentStrong
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Text {
                        text: onlineNavItem.modelData.label
                        color: root.activeSection === onlineNavItem.modelData.key ? root.accentColor : tokens.pageAccentStrong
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
            color: Qt.darker(tokens.pageAccentStrong, 1.4)
            border.width: 1
            border.color: tokens.pageAccentStrong

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Image {
                    source: "qrc:/assets/primitives/icons/toolbar/toolbar-publish.svg"
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    text: "部署项目"
                    color: tokens.pageAccentStrong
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
