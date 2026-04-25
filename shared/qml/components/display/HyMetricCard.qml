pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "指标"
    property string value: "--"
    property string unit: ""
    property string status: "normal"
    property string trend: "stable"
    property bool emphasis: false
    property color toneColor: "#2dc6ff"
    property color panelColor: "#0d1d2b"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"
    readonly property color statusColor: {
        if (status === "alarm") {
            return "#ff6f6f"
        }
        if (status === "warning") {
            return "#ffb24d"
        }
        return toneColor
    }

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        radius: 4
        color: root.toneColor
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        Text {
            text: root.title
            color: root.mutedTextColor
            font.pixelSize: 12
        }

        Text {
            text: root.value
            color: root.textColor
            font.pixelSize: root.emphasis ? 40 : 36
            font.bold: true
        }

        Row {
            spacing: 8

            Text {
                text: root.unit
                color: root.toneColor
                font.pixelSize: 13
                font.bold: true
            }

            Text {
                text: root.trend
                color: root.mutedTextColor
                font.pixelSize: 11
                visible: root.trend.length > 0
            }

            Text {
                text: root.status
                color: root.statusColor
                font.pixelSize: 11
                font.bold: true
                visible: root.status.length > 0
            }
        }
    }
}
