pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property var rows: []
    property color panelColor: "#0b1722"
    property color lineColor: "#17364d"
    property color rowColor: "#0b1722"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: root.title
            color: root.textColor
            font.pixelSize: 18
            font.bold: true
        }

        Repeater {
            model: root.rows

            delegate: Rectangle {
                id: alarmRow
                required property var modelData
                width: parent.width
                height: 42
                radius: 8
                color: root.rowColor
                border.width: 1
                border.color: root.lineColor

                Row {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 10

                    Image {
                        width: 16
                        height: 16
                        anchors.verticalCenter: parent.verticalCenter
                        source: alarmRow.modelData.state === "alarm"
                                ? "qrc:/runtime/assets/icons/monitoring/warning-triangle.svg"
                                : "qrc:/runtime/assets/icons/monitoring/status-node.svg"
                        fillMode: Image.PreserveAspectFit
                    }

                    Text {
                        width: 56
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.time
                        color: root.mutedTextColor
                        font.pixelSize: 11
                    }

                    Text {
                        width: 78
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.tag
                        color: root.textColor
                        font.pixelSize: 11
                        font.bold: true
                    }

                    Text {
                        width: parent.width - 180
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.message
                        color: root.textColor
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}
