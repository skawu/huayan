pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string text: "执行"
    property string hint: ""
    property color accentColor: "#2dc6ff"
    property color panelColor: "#102637"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    signal actionTriggered()

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.centerIn: parent
        spacing: 4

        Text {
            text: root.text
            color: root.textColor
            font.pixelSize: 14
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            visible: root.hint.length > 0
            text: root.hint
            color: root.mutedTextColor
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        radius: 4
        color: root.accentColor
        opacity: 0.9
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onEntered: root.opacity = 0.95
        onExited: root.opacity = 1.0
        onClicked: root.actionTriggered()
    }
}
