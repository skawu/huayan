pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../components"
import "../prototype/device-library/components"

import "../../../common/qml/theme" as SharedTokens

Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    // ── Device mock data ──
    readonly property var _devices: [
        // PLC
        { name: "SIEMENS S7-1200", brand: "SIEMENS", protocol: "PROFINET", icon: "▣", iconColor: tokens.pageAccentPrimary, cat: "PLC" },
        { name: "SIEMENS S7-1500", brand: "SIEMENS", protocol: "PROFINET", icon: "▣", iconColor: tokens.pageAccentPrimary, cat: "PLC" },
        { name: "Mitsubishi FX5U", brand: "Mitsubishi", protocol: "EtherNet/IP", icon: "▣", iconColor: tokens.pageWarning, cat: "PLC" },
        { name: "Omron NX1P", brand: "Omron", protocol: "EtherCAT", icon: "▣", iconColor: tokens.pageAccentPrimary, cat: "PLC" },
        { name: "Schneider M221", brand: "Schneider", protocol: "Modbus TCP", icon: "▣", iconColor: tokens.pageAccentStrong, cat: "PLC" },
        { name: "Beckhoff CX9020", brand: "Beckhoff", protocol: "EtherCAT", icon: "▣", iconColor: tokens.colorDanger, cat: "PLC" },
        // 变频器
        { name: "SIEMENS G120", brand: "SIEMENS", protocol: "PROFINET", icon: "⚡", iconColor: tokens.pageAccentStrong, cat: "变频器" },
        { name: "ABB ACS580", brand: "ABB", protocol: "Modbus RTU", icon: "⚡", iconColor: tokens.pageWarning, cat: "变频器" },
        { name: "Danfoss FC302", brand: "Danfoss", protocol: "PROFIBUS", icon: "⚡", iconColor: tokens.colorDanger, cat: "变频器" },
        { name: "Schneider ATV630", brand: "Schneider", protocol: "Modbus TCP", icon: "⚡", iconColor: tokens.pageAccentStrong, cat: "变频器" },
        // 仪表
        { name: "E+H Promag 300", brand: "E+H", protocol: "HART", icon: "◉", iconColor: tokens.pageAccentPrimary, cat: "仪表" },
        { name: "Rosemount 3051", brand: "Emerson", protocol: "HART", icon: "◉", iconColor: tokens.pageAccentStrong, cat: "仪表" },
        { name: "Yokogawa EJX110", brand: "Yokogawa", protocol: "BRAIN", icon: "◉", iconColor: tokens.pageWarning, cat: "仪表" },
        // 传感器
        { name: "SICK WL12-3P", brand: "SICK", protocol: "IO-Link", icon: "◎", iconColor: tokens.pageSuccess, cat: "传感器" },
        { name: "Turck BIM-IKT", brand: "Turck", protocol: "IO-Link", icon: "◎", iconColor: tokens.pageAccentPrimary, cat: "传感器" },
        { name: "Balluff BTL7", brand: "Balluff", protocol: "IO-Link", icon: "◎", iconColor: tokens.pageWarning, cat: "传感器" },
        { name: "IFM SM8000", brand: "IFM", protocol: "IO-Link", icon: "◎", iconColor: tokens.pageAccentStrong, cat: "传感器" },
        // 执行器
        { name: "AUMA SQ 14.2", brand: "AUMA", protocol: "Modbus RTU", icon: "⊞", iconColor: tokens.pageWarning, cat: "执行器" },
        { name: "Festo DFPD", brand: "Festo", protocol: "IO-Link", icon: "⊞", iconColor: tokens.pageAccentPrimary, cat: "执行器" },
        { name: "Rotork IQ3", brand: "Rotork", protocol: "Modbus RTU", icon: "⊞", iconColor: tokens.pageAccentStrong, cat: "执行器" },
        // 通信模块
        { name: "MGate MB3170", brand: "Moxa", protocol: "Modbus TCP", icon: "⬡", iconColor: tokens.pageWarning, cat: "通信模块" },
        { name: "PB-G ETHCAN", brand: "HMS", protocol: "CANopen", icon: "⬡", iconColor: tokens.pageAccentPrimary, cat: "通信模块" },
        { name: "LM Gateway404", brand: "LerTech", protocol: "MQTT", icon: "⬡", iconColor: tokens.pageAccentStrong, cat: "通信模块" },
        // 其他
        { name: "TP1200 Comfort", brand: "SIEMENS", protocol: "PROFINET", icon: "▢", iconColor: tokens.pageAccentPrimary, cat: "其他" },
        { name: "Quint-S-24DC/20", brand: "Phoenix", protocol: "-", icon: "▢", iconColor: tokens.pageTextSecondary, cat: "其他" }
    ]

    property int _viewMode: 0  // 0 = grid, 1 = list

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ═══════════════════════════════════════════════
        // LEFT PANEL — Category Tree (~220px)
        // ═══════════════════════════════════════════════
        HyDeviceCategoryTree {
            id: categoryTree
            Layout.preferredWidth: 220
            Layout.minimumWidth: 180
            Layout.fillHeight: true
        }

        // ═══════════════════════════════════════════════
        // RIGHT CONTENT AREA
        // ═══════════════════════════════════════════════
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: HyDesignerPageTheme.bgDark

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // ── TOP BAR ──
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 52
                    color: HyDesignerPageTheme.bgTopbar
                    border.width: 1
                    border.color: HyDesignerPageTheme.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 12

                        // Page title
                        Text {
                            text: "设备库"
                            color: HyDesignerPageTheme.ink
                            font.pixelSize: 16
                            font.bold: true
                            font.family: HyDesignerPageTheme.headingFont
                        }

                        // Divider
                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            Layout.topMargin: 10
                            Layout.bottomMargin: 10
                            color: HyDesignerPageTheme.border
                        }

                        // Search input
                        Rectangle {
                            Layout.preferredWidth: 220
                            implicitHeight: 30
                            radius: HyDesignerPageTheme.radiusSm
                            color: HyDesignerPageTheme.bgDark
                            border.width: 1
                            border.color: HyDesignerPageTheme.border

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 4
                                spacing: 4

                                Text {
                                    text: "搜索设备..."
                                    color: HyDesignerPageTheme.muted
                                    font.pixelSize: 12
                                    font.family: HyDesignerPageTheme.bodyFont
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: "⌕"
                                    color: HyDesignerPageTheme.muted
                                    font.pixelSize: 14
                                }
                            }
                        }

                        // Filter: 品牌
                        FilterBtn { label: "品牌" }
                        // Filter: 类型
                        FilterBtn { label: "类型" }
                        // Filter: 协议
                        FilterBtn { label: "协议" }

                        Item { Layout.fillWidth: true }

                        // Device count
                        Text {
                            text: root._devices.length + " 个设备"
                            color: HyDesignerPageTheme.muted
                            font.pixelSize: 11
                            font.family: HyDesignerPageTheme.bodyFont
                        }

                        // View toggle button
                        Rectangle {
                            implicitWidth: 60; implicitHeight: 28
                            radius: HyDesignerPageTheme.radiusSm
                            color: HyDesignerPageTheme.bgDark
                            border.width: 1
                            border.color: HyDesignerPageTheme.border

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 2
                                spacing: 2

                                // Grid view button
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 3
                                    color: root._viewMode === 0
                                        ? HyDesignerPageTheme.accent
                                        : "transparent"

                                    Text {
                                        anchors.centerIn: parent
                                        text: "⊞"
                                        color: root._viewMode === 0
                                            ? HyDesignerPageTheme.bgDark
                                            : HyDesignerPageTheme.muted
                                        font.pixelSize: 13
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root._viewMode = 0
                                    }
                                }

                                // List view button
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 3
                                    color: root._viewMode === 1
                                        ? HyDesignerPageTheme.accent
                                        : "transparent"

                                    Text {
                                        anchors.centerIn: parent
                                        text: "≡"
                                        color: root._viewMode === 1
                                            ? HyDesignerPageTheme.bgDark
                                            : HyDesignerPageTheme.muted
                                        font.pixelSize: 13
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root._viewMode = 1
                                    }
                                }
                            }
                        }
                    }
                }

                // ── CONTENT AREA ──
                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    // Grid view
                    GridView {
                        id: deviceGrid
                        anchors.fill: parent
                        anchors.margins: 16
                        cellWidth: 170
                        cellHeight: 164
                        clip: true
                        visible: root._viewMode === 0

                        model: root._devices

                        delegate: HyDeviceCard {
                            width: deviceGrid.cellWidth - 10
                            height: deviceGrid.cellHeight - 14
                            deviceName: modelData.name
                            brand: modelData.brand
                            protocol: modelData.protocol
                            iconText: modelData.icon
                            iconColor: modelData.iconColor
                            viewMode: root._viewMode
                        }
                    }

                    // List view
                    ListView {
                        id: deviceList
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8
                        clip: true
                        visible: root._viewMode === 1

                        model: root._devices

                        delegate: Rectangle {
                            width: deviceList.width
                            height: 52
                            radius: HyDesignerPageTheme.radiusSm
                            color: rowHover.hovered
                                ? HyDesignerPageTheme.panelSoft
                                : HyDesignerPageTheme.panel

                            Rectangle {
                                anchors.fill: parent
                                radius: parent.radius
                                color: "transparent"
                                border.width: 1
                                border.color: rowHover.hovered
                                    ? HyDesignerPageTheme.highlight
                                    : HyDesignerPageTheme.border
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 12

                                // Icon
                                Rectangle {
                                    Layout.preferredWidth: 32
                                    Layout.preferredHeight: 32
                                    radius: 4
                                    color: Qt.rgba(32/255, 201/255, 151/255, 0.1)
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.icon
                                        color: modelData.iconColor
                                        font.pixelSize: 16
                                    }
                                }

                                // Device name
                                Text {
                                    text: modelData.name
                                    color: HyDesignerPageTheme.ink
                                    font.pixelSize: 12
                                    font.bold: true
                                    font.family: HyDesignerPageTheme.bodyFont
                                    Layout.preferredWidth: 200
                                }

                                // Brand
                                Rectangle {
                                    implicitWidth: brandText.implicitWidth + 10
                                    implicitHeight: 18
                                    radius: 3
                                    color: Qt.rgba(78/255, 178/255, 255/255, 0.12)
                                    Text {
                                        id: brandText
                                        anchors.centerIn: parent
                                        text: modelData.brand
                                        color: HyDesignerPageTheme.highlight
                                        font.pixelSize: 10
                                        font.family: HyDesignerPageTheme.bodyFont
                                    }
                                }

                                // Protocol
                                Rectangle {
                                    implicitWidth: protoText.implicitWidth + 10
                                    implicitHeight: 18
                                    radius: 3
                                    color: Qt.rgba(32/255, 201/255, 151/255, 0.12)
                                    Text {
                                        id: protoText
                                        anchors.centerIn: parent
                                        text: modelData.protocol
                                        color: HyDesignerPageTheme.accent
                                        font.pixelSize: 10
                                        font.family: HyDesignerPageTheme.bodyFont
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            HoverHandler {
                                id: rowHover
                            }
                        }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════
    // INLINE COMPONENT: FilterBtn
    // ═══════════════════════════════════════════════
    component FilterBtn: Rectangle {
        property string label: ""

        implicitWidth: Math.max(labelTxt.implicitWidth + 20, 60)
        implicitHeight: 28
        radius: HyDesignerPageTheme.radiusSm
        color: HyDesignerPageTheme.bgDark
        border.width: 1
        border.color: HyDesignerPageTheme.border

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 4
            spacing: 4

            Text {
                id: labelTxt
                text: label
                color: HyDesignerPageTheme.muted
                font.pixelSize: 11
                font.family: HyDesignerPageTheme.bodyFont
            }

            Text {
                text: "▾"
                color: HyDesignerPageTheme.muted
                font.pixelSize: 8
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            hoverEnabled: true
        }
    }
}
