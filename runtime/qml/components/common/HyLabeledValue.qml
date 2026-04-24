pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string label: "字段"
    property string value: "--"
    property string unit: ""
    property color panelColor: "#0d1d2b"
    property color lineColor: "#214767"
    property color labelColor: "#7e97ac"
    property color valueColor: "#dbe8f2"
    property color unitColor: "#2dc6ff"

    radius: 10
    color: panelColor
    border.width: 1
    border.color: lineColor

    Row {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Text {
            width: Math.max(parent.width * 0.4, 90)
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.labelColor
            font.pixelSize: 12
            elide: Text.ElideRight
        }

        Text {
            width: Math.max(parent.width * 0.4, 80)
            anchors.verticalCenter: parent.verticalCenter
            text: root.value
            color: root.valueColor
            font.pixelSize: 14
            font.bold: true
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
        }

        Text {
            visible: root.unit.length > 0
            width: 48
            anchors.verticalCenter: parent.verticalCenter
            text: root.unit
            color: root.unitColor
            font.pixelSize: 11
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
        }
    }
}
