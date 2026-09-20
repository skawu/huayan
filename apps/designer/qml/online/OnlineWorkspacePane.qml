pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 在线模式工作区面板。
///
/// 包含在线模式专用的子面板：连接配置、Runtime 状态、数据源配置。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color accentColor: tokens.pageAccentStrong
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"

    /// 当前活动的在线子面板： "connection" | "status" | "datasource"
    property string activeOnlineSection: "connection"

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ── 左侧在线导航 ──
        Rectangle {
            Layout.preferredWidth: 160
            Layout.fillHeight: true
            color: Qt.darker(panelAltColor, 1.05)
            radius: 8

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4

                Text {
                    text: "在线管理"
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.headingFontFamily
                    Layout.bottomMargin: 4
                }

                Repeater {
                    model: [
                        { key: "connection", label: "连接配置", icon: "[-]" },
                        { key: "status", label: "Runtime 状态", icon: "[*]" },
                        { key: "datasource", label: "数据源", icon: "[D]" }
                    ]

                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 36
                        radius: 6
                        color: root.activeOnlineSection === modelData.key ? tokens.pageSurfacePanelRaised : "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 8

                            Text {
                                text: modelData.icon
                                color: root.activeOnlineSection === modelData.key ? root.accentColor : root.mutedInkColor
                                font.pixelSize: 12
                                font.family: root.monoFontFamily
                            }

                            Text {
                                text: modelData.label
                                color: root.activeOnlineSection === modelData.key ? root.accentColor : root.mutedInkColor
                                font.pixelSize: 12
                                font.family: root.headingFontFamily
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                root.activeOnlineSection = modelData.key
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        // ── 右侧内容区 ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: root.panelColor
            radius: 8

            Loader {
                id: onlineSectionLoader
                anchors.fill: parent
                anchors.margins: 8
                sourceComponent: {
                    switch (root.activeOnlineSection) {
                    case "connection": return mqttConnectionPanel
                    case "status": return onlineStatusPanel
                    case "datasource": return dataSourceConfigPanel
                    default: return mqttConnectionPanel
                    }
                }
            }
        }
    }

    // ── 子面板组件 ──
    Component {
        id: mqttConnectionPanel
        MqttConnectionPanel {
            panelColor: root.panelColor
            borderColor: root.borderColor
            inkColor: root.inkColor
            mutedInkColor: root.mutedInkColor
            accentColor: root.accentColor
            headingFontFamily: root.headingFontFamily
            monoFontFamily: root.monoFontFamily
        }
    }

    Component {
        id: onlineStatusPanel
        OnlineStatusPanel {
            panelColor: root.panelColor
            borderColor: root.borderColor
            inkColor: root.inkColor
            mutedInkColor: root.mutedInkColor
            accentColor: root.accentColor
            headingFontFamily: root.headingFontFamily
            monoFontFamily: root.monoFontFamily
        }
    }

    Component {
        id: dataSourceConfigPanel
        DataSourceConfigPanel {
            panelColor: root.panelColor
            borderColor: root.borderColor
            inkColor: root.inkColor
            mutedInkColor: root.mutedInkColor
            accentColor: root.accentColor
            headingFontFamily: root.headingFontFamily
            monoFontFamily: root.monoFontFamily
        }
    }
}
