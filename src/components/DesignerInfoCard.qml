pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property color inkColor: "#dce7ef"
    property color mutedInkColor: "#8aa0b5"
    property color panelColor: "#111a22"
    property color borderColor: "#223443"
    property string title: ""
    property string body: ""

    Layout.fillWidth: true
    implicitHeight: 64
    radius: 10
    color: root.panelColor
    border.width: 1
    border.color: root.borderColor

    Column {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 3

        Text {
            text: root.title
            color: root.inkColor
            font.pixelSize: 10
            font.bold: true
        }

        Text {
            text: root.body
            color: root.mutedInkColor
            font.pixelSize: 9
            wrapMode: Text.WordWrap
            width: parent.width
        }
    }
}
