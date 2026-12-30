pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfacePanel
    clip: true

    // ── Category tree model ──
    readonly property var _tree: ({
        "常用设备": [
            "变频水泵", "三相电机", "电动阀门",
            "压力变送器", "温度传感器", "流量计"
        ],
        "PLC": [
            "SIEMENS S7-1200", "SIEMENS S7-1500",
            "Mitsubishi FX5U", "Omron NX1P",
            "Schneider M221", "Beckhoff CX系列"
        ],
        "变频器": [
            "SIEMENS G120", "ABB ACS580",
            "Danfoss FC302", "Schneider ATV630",
            "Mitsubishi FR-A800"
        ],
        "仪表": [
            "流量计", "压力表", "温度计",
            "液位计", "电能表", "分析仪"
        ],
        "传感器": [
            "温度传感器", "压力传感器",
            "振动传感器", "位移传感器",
            "接近开关", "光电开关"
        ],
        "执行器": [
            "电动阀门", "气动阀门",
            "电动执行器", "气动执行器",
            "电磁阀"
        ],
        "通信模块": [
            "Modbus TCP", "PROFINET IO",
            "EtherNet/IP", "Profibus DP",
            "CANopen", "MQTT网关"
        ],
        "其他": [
            "HMI面板", "工业电源",
            "隔离器", "浪涌保护器"
        ]
    })

    readonly property var _categoryOrder: [
        "常用设备", "PLC", "变频器", "仪表",
        "传感器", "执行器", "通信模块", "其他"
    ]

    /// Selected key — category name OR "category/itemName"
    property string _selectedKey: ""

    /// Expansion state
    property var _expanded: ({})

    function _toggleExpand(key) {
        var next = {}
        for (var k in _expanded) next[k] = _expanded[k]
        next[key] = !_expanded[key]
        _expanded = next
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Header ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 40
            color: HyTokens.surfaceCanvaser

            Label {
                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                text: "设备类别"
                color: HyTokens.textPrimary
                font.pixelSize: 13
                font.bold: true
                font.family: HyTokens.fontFamily
            }
        }

        // ── Tree scroll area ──
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            Flickable {
                contentWidth: parent.width
                contentHeight: treeColumn.height
                boundsBehavior: Flickable.StopAtBounds

                Column {
                    id: treeColumn
                    width: root.width

                    Repeater {
                        model: root._categoryOrder

                        delegate: Column {
                            id: categoryGroup
                            width: root.width
                            property string catName: modelData

                            // ── Category Row ──
                            Rectangle {
                                width: root.width
                                height: 34
                                color: {
                                    if (root._selectedKey === catName) return HyTokens.selectionBackground
                                    if (catHover.containsMouse && root._selectedKey !== catName) return Qt.rgba(1, 1, 1, 0.04)
                                    return "transparent"
                                }

                                // Active left accent bar
                                Rectangle {
                                    visible: root._selectedKey === catName
                                    x: 0; y: 4
                                    width: 3; height: parent.height - 8
                                    radius: 2
                                    color: HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 6

                                    // Chevron
                                    Text {
                                        visible: (root._tree[catName] || []).length > 0
                                        text: root._expanded[catName] === true ? "\u25BC" : "\u25B6"
                                        color: root._selectedKey === catName
                                            ? HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                            : HyTokens.textSecondary
                                        font.pixelSize: 9
                                        Layout.preferredWidth: 14
                                        Layout.alignment: Qt.AlignVCenter
                                    }

                                    Text {
                                        text: catName
                                        color: root._selectedKey === catName
                                            ? HyTokens.selectedForeground(true, HyTokens.textPrimary)
                                            : HyTokens.textSecondary
                                        font.pixelSize: 12
                                        font.bold: root._selectedKey === catName
                                        font.family: HyTokens.fontFamily
                                        Layout.alignment: Qt.AlignVCenter
                                    }

                                    Item { Layout.fillWidth: true }

                                    // Sub-category count badge
                                    Rectangle {
                                        visible: root._selectedKey === catName
                                        Layout.alignment: Qt.AlignVCenter
                                        implicitWidth: 22; implicitHeight: 16
                                        radius: 8
                                        color: HyTokens.brandPrimary
                                        Text {
                                            anchors.centerIn: parent
                                            text: (root._tree[catName] || []).length
                                            color: HyTokens.surfaceCanvas
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: HyTokens.fontFamily
                                        }
                                    }
                                }

                                MouseArea {
                                    id: catHover
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        root._selectedKey = catName
                                        var kids = root._tree[catName] || []
                                        if (kids.length > 0) root._toggleExpand(catName)
                                    }
                                }
                            }

                            // ── Sub-categories ──
                            Column {
                                visible: root._expanded[catName] === true
                                         && (root._tree[catName] || []).length > 0
                                width: root.width

                                Repeater {
                                    model: root._tree[catName] || []

                                    delegate: Rectangle {
                                        width: root.width
                                        height: 30
                                        property string itemKey: catName + "/" + modelData
                                        color: {
                                            if (root._selectedKey === itemKey) return HyTokens.selectionBackground
                                            if (itemHover.containsMouse && root._selectedKey !== itemKey) return Qt.rgba(1, 1, 1, 0.03)
                                            return "transparent"
                                        }

                                        // Active left accent bar
                                        Rectangle {
                                            visible: root._selectedKey === itemKey
                                            x: 0; y: 4
                                            width: 3; height: parent.height - 8
                                            radius: 2
                                            color: HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                        }

                                        Text {
                                            text: modelData
                                            color: root._selectedKey === itemKey
                                                ? HyTokens.selectedForeground(true, HyTokens.textPrimary)
                                                : HyTokens.textSecondary
                                            font.pixelSize: 11
                                            font.family: HyTokens.fontFamily
                                            anchors {
                                                verticalCenter: parent.verticalCenter
                                                left: parent.left
                                                leftMargin: 28
                                            }
                                        }

                                        MouseArea {
                                            id: itemHover
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root._selectedKey = itemKey
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
