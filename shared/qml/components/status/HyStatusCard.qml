pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "状态卡"
    property string value: ""
    property string status: ""
    property string subtitle: ""
    property string severity: "normal"
    property color toneColor: "#4bd6a3"
    property color panelColor: "#102637"
    property color lineColor: "#17364d"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"
    readonly property string statusText: status.length > 0 ? status : value
    readonly property color severityColor: {
        if (severity === "alarm") {
            return "#ff6f6f"
        }
        if (severity === "warning") {
            return "#ffb24d"
        }
        return toneColor
    }

    radius: 16
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6

        Text {
            text: root.title
            color: root.mutedTextColor
            font.pixelSize: 11
        }

        Text {
            text: root.statusText
            color: root.severityColor
            font.pixelSize: 26
            font.bold: true
        }

        Text {
            text: root.subtitle
            color: root.mutedTextColor
            font.pixelSize: 11
            wrapMode: Text.WordWrap
            visible: root.subtitle.length > 0
        }

        Rectangle {
            width: 96
            height: 3
            radius: 2
            color: root.severityColor
        }
    }
}
