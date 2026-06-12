pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 功能块属性编辑面板
///
/// 显示当前选中 FB 的详细信息及可编辑属性。
/// 左侧显示端口列表（事件输入/输出，数据输入/输出），
/// 右侧显示选中端口的详细参数。
Rectangle {
    id: root

    // ── Properties ──
    property string selectedFBName: ""
    property var selectedFBDataInputs: []
    property var selectedFBDataOutputs: []
    property var selectedFBEventInputs: []
    property var selectedFBEventOutputs: []
    property var controller: null

    property color panelColor: "#101a26"
    property color panelAltColor: "#0d1621"
    property color panelSoftColor: "#152534"
    property color borderColor: "#23425f"
    property color accentColor: "#20c997"
    property color accentSoftColor: "#14362e"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property color highlightColor: "#2f9cff"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    color: panelColor
    border.width: 1
    border.color: borderColor
    radius: 8

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // Header
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            color: panelAltColor
            radius: 6
            border.width: 1
            border.color: borderColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Text {
                    text: "⚙"
                    color: accentColor
                    font.pixelSize: 14
                }

                Text {
                    text: root.selectedFBName.length > 0 ? root.selectedFBName : "未选择功能块"
                    color: root.selectedFBName.length > 0 ? inkColor : mutedInkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: root.headingFontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
        }

        // Tab bar for port categories
        TabBar {
            id: portTabBar
            Layout.fillWidth: true
            visible: root.selectedFBName.length > 0
            implicitHeight: 28
            background: Rectangle {
                color: "transparent"
            }

            TabButton {
                text: "事件入"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "事件出"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "数据入"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "数据出"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Port list content area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.selectedFBName.length > 0

            StackLayout {
                anchors.fill: parent
                currentIndex: portTabBar.currentIndex

                // Tab 0: Event Inputs
                Item {
                    clip: true
                    ListView {
                        anchors.fill: parent
                        anchors.margins: 8
                        model: root.selectedFBEventInputs || []
                        delegate: Rectangle {
                            width: parent ? parent.width : 200
                            height: 32
                            color: "transparent"
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                x: 8
                                text: modelData.name || modelData
                                color: root.inkColor
                                font.pixelSize: 12
                                font.family: root.monoFontFamily
                            }
                        }
                    }
                }

                // Tab 1: Event Outputs
                Item {
                    clip: true
                    ListView {
                        anchors.fill: parent
                        anchors.margins: 8
                        model: root.selectedFBEventOutputs || []
                        delegate: Rectangle {
                            width: parent ? parent.width : 200
                            height: 32
                            color: "transparent"
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                x: 8
                                text: modelData.name || modelData
                                color: root.inkColor
                                font.pixelSize: 12
                                font.family: root.monoFontFamily
                            }
                        }
                    }
                }

                // Tab 2: Data Inputs
                ListView {
                    id: dataInputList
                    model: root.selectedFBDataInputs
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 36
                        color: panelAltColor
                        radius: 4
                        border.width: 1
                        border.color: borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: modelData.name || ""
                                    color: inkColor
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: modelData.comment || ""
                                    color: mutedInkColor
                                    font.pixelSize: 9
                                    font.family: root.bodyFontFamily
                                    elide: Text.ElideRight
                                }
                            }

                            Text {
                                text: modelData.defaultValue ? String(modelData.defaultValue) : ""
                                color: accentColor
                                font.pixelSize: 10
                                font.family: root.monoFontFamily
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }

                // Tab 3: Data Outputs
                ListView {
                    id: dataOutputList
                    model: root.selectedFBDataOutputs
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 36
                        color: panelAltColor
                        radius: 4
                        border.width: 1
                        border.color: borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: modelData.name || ""
                                    color: inkColor
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: modelData.comment || ""
                                    color: mutedInkColor
                                    font.pixelSize: 9
                                    font.family: root.bodyFontFamily
                                    elide: Text.ElideRight
                                }
                            }

                            Text {
                                text: modelData.defaultValue ? String(modelData.defaultValue) : ""
                                color: highlightColor
                                font.pixelSize: 10
                                font.family: root.monoFontFamily
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }
            }
        }

        // Placeholder when no FB selected
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.selectedFBName.length === 0
            color: "transparent"

            Column {
                anchors.centerIn: parent
                spacing: 8

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "◈"
                    color: mutedInkColor
                    font.pixelSize: 28
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "在设备树中选择一个功能块"
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.bodyFontFamily
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "以查看和编辑属性"
                    color: mutedInkColor
                    font.pixelSize: 10
                    font.family: root.bodyFontFamily
                }
            }
        }
    }
}
