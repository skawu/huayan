pragma ComponentBehavior: Bound

import QtQuick
Item {
    id: root

    property var theme
    property var summaryItems: []

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: root.theme.themeSurfaceDeep
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 18
        y: 48
        width: parent.width - 36
        height: parent.height - 64
        radius: 16
        color: "#0c1824"
        border.width: 1
        border.color: "#183042"
        opacity: 0.84
    }

    Rectangle {
        x: 28
        y: 54
        width: parent.width - 56
        height: 2
        radius: 1
        color: root.theme.themeSoftLine
        opacity: 0.24
    }

    Rectangle {
        x: 16
        y: 12
        width: parent.width - 32
        height: 24
        radius: 8
        color: "#102335"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 10
            spacing: 12

            Text { text: "OPERATIONS BAND"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Production / Storage / Alarm / Notes"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    Row {
        x: 28
        y: 62
        width: parent.width - 56
        height: parent.height - 80
        spacing: 0

        Repeater {
            model: root.summaryItems

            delegate: Item {
                id: summaryColumn
                required property int index
                required property var modelData

                width: parent.width / Math.max(root.summaryItems.length, 1)
                height: parent.height

                Rectangle {
                    visible: summaryColumn.index > 0
                    x: 0
                    y: 8
                    width: 1
                    height: parent.height - 16
                    color: "#183042"
                    opacity: 0.34
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: 14
                    anchors.leftMargin: summaryColumn.index > 0 ? 22 : 14
                    spacing: 8

                    Row {
                        spacing: 8

                        Rectangle {
                            width: 8
                            height: 18
                            radius: 4
                            color: summaryColumn.modelData.tone
                        }

                        Text {
                            text: summaryColumn.modelData.title
                            color: root.theme.themeText
                            font.pixelSize: 14
                            font.bold: true
                        }
                    }

                    Text {
                        text: summaryColumn.modelData.description
                        color: root.theme.themeMuted
                        width: parent.width
                        wrapMode: Text.WordWrap
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
