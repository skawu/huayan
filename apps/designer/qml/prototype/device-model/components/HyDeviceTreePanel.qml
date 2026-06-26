pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            text: "设备模型"
            color: HyPrototypeTheme.ink
            font.pixelSize: 15
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        ListView {
            id: treeView
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 2
            clip: true

            model: ListModel {
                ListElement { text: "通用设备模型"; level: 0; active: false }
                ListElement { text: "电机模型"; level: 1; active: false }
                ListElement { text: "水泵模型"; level: 1; active: false }
                ListElement { text: "阀门模型"; level: 1; active: false }
                ListElement { text: "煤矿运输系统"; level: 0; active: false }
                ListElement { text: "皮带机模型"; level: 1; active: true }
                ListElement { text: "转载点模型"; level: 1; active: false }
                ListElement { text: "煤仓模型"; level: 1; active: false }
                ListElement { text: "摄像头模型"; level: 1; active: false }
            }

            delegate: Item {
                id: delItem
                required property string text
                required property int level
                required property bool active

                width: treeView.width
                implicitHeight: 28

                Rectangle {
                    anchors.fill: parent
                    radius: 5
                    color: {
                        if (delItem.active) return HyPrototypeTheme.panelSoft
                        if (hoverHandler.hovered) return HyPrototypeTheme.panelAlt
                        return "transparent"
                    }
                    border.width: delItem.active ? 1 : 0
                    border.color: HyPrototypeTheme.highlight
                }

                HoverHandler { id: hoverHandler }

                Text {
                    x: 8 + delItem.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (delItem.level === 0 ? "▸ " : "  └ ") + delItem.text
                    color: delItem.active ? HyPrototypeTheme.ink : HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.bold: delItem.active
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        var m = treeView.model
                        for (var i = 0; i < m.count; i++)
                            m.setProperty(i, "active", false)
                        m.setProperty(index, "active", true)
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 72
            radius: 8
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border
            Column {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6
                Text {
                    text: "模板状态"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 11
                    font.family: HyPrototypeTheme.bodyFont
                }
                Text {
                    text: "字段 9 / 命令 3 / 报警 4"
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 13
                    font.bold: true
                    font.family: HyPrototypeTheme.monoFont
                }
            }
        }
    }
}
