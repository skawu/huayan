pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: "transparent"

    RowLayout {
        anchors.fill: parent
        spacing: 8

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panel
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6
                    Text { text: "报警模板"; color: HyPrototypeTheme.ink; font.pixelSize: 14; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "跑偏报警\n打滑报警\n堆煤报警\n过载报警"; color: HyPrototypeTheme.muted; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; lineHeight: 1.2 }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panel
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6
                    Text { text: "趋势模板"; color: HyPrototypeTheme.ink; font.pixelSize: 14; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "带速趋势\n电流趋势\n温度趋势\n负载趋势"; color: HyPrototypeTheme.muted; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; lineHeight: 1.2 }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                anchors.fill: parent
                radius: 8
                color: HyPrototypeTheme.panel
                border.width: 1
                border.color: HyPrototypeTheme.border
                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6
                    Text { text: "通信映射建议"; color: HyPrototypeTheme.ink; font.pixelSize: 14; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                    Text { text: "Modbus: 40001-40009\nMQTT: belt/{id}/state\nOPC UA: /Device/Belt"; color: HyPrototypeTheme.muted; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; lineHeight: 1.2 }
                }
            }
        }
    }
}
