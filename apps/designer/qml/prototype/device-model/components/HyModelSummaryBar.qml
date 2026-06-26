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

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 18

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Text { text: "模型名称"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                    Text { text: "皮带机模型"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "BeltConveyor"; color: HyPrototypeTheme.highlight; font.pixelSize: 11; font.family: HyPrototypeTheme.monoFont }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Text { text: "模型类型"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                    Text { text: "输送设备"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "工业设备"; color: HyPrototypeTheme.highlight; font.pixelSize: 11; font.family: HyPrototypeTheme.monoFont }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Text { text: "默认通信"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                    Text { text: "Modbus TCP"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "可映射 MQTT"; color: HyPrototypeTheme.highlight; font.pixelSize: 11; font.family: HyPrototypeTheme.monoFont }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Text { text: "默认画面"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                    Text { text: "皮带机图元"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "含状态色规则"; color: HyPrototypeTheme.highlight; font.pixelSize: 11; font.family: HyPrototypeTheme.monoFont }
                }
            }
        }
    }
}
