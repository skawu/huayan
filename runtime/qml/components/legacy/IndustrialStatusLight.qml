pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property string label: ""
    property string state: "normal"
    property bool showLabel: false
    property url iconSource: "qrc:/runtime/assets/icons/monitoring/status-node.svg"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    width: showLabel ? 110 : 18
    height: 18

    readonly property color stateColor: {
        if (state === "alarm") {
            return "#ff6f6f"
        }
        if (state === "stopped") {
            return "#ffb24d"
        }
        if (state === "offline") {
            return "#6e7f90"
        }
        return "#4bd6a3"
    }

    Row {
        anchors.fill: parent
        spacing: 8

        Rectangle {
            width: 18
            height: 18
            radius: 9
            color: "transparent"
            border.width: 0

            Image {
                anchors.fill: parent
                source: root.iconSource
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            Rectangle {
                anchors.centerIn: parent
                width: 10
                height: 10
                radius: 5
                color: root.stateColor
            }
        }

        Text {
            visible: root.showLabel
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.textColor
            font.pixelSize: 11
            font.bold: true
        }
    }
}
