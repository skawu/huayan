pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property var theme
    property var items: []

    function bandAt(index) {
        return index < root.items.length ? root.items[index] : { title: "", tone: root.theme.themeAccent, description: "" }
    }

    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        radius: 20
        color: root.theme.themeSurfaceDeep
        border.width: 1
        border.color: root.theme.themeLine

        Column {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            Rectangle {
                width: parent.width
                height: 30
                radius: 10
                color: "#091623"
                border.width: 1
                border.color: root.theme.themeSoftLine

                Row {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 16

                    Text {
                        text: "JOINT MONITOR BAND"
                        color: root.theme.themeText
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Text {
                        text: "dispatch / alarm focus / field watch / shift notes"
                        color: root.theme.themeMuted
                        font.pixelSize: 11
                    }
                }
            }

            Row {
                width: parent.width
                height: parent.height - 42
                spacing: 12

                Repeater {
                    model: [0, 1, 2, 3]

                    delegate: Item {
                        id: jointBandItem
                        required property int modelData
                        required property int index
                        width: (parent.width - 36) / 4
                        height: parent.height

                        Rectangle {
                            anchors.fill: parent
                            radius: 14
                            color: jointBandItem.index === 0 ? "#102435" : "#0d1b29"
                            border.width: 1
                            border.color: root.theme.themeSoftLine
                        }

                        Column {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 8

                            Row {
                                spacing: 8

                                Rectangle {
                                    width: 8
                                    height: 18
                                    radius: 4
                                    color: root.bandAt(jointBandItem.modelData).tone
                                }

                                Text {
                                    text: root.bandAt(jointBandItem.modelData).title
                                    color: root.theme.themeText
                                    font.pixelSize: 14
                                    font.bold: true
                                }
                            }

                            Rectangle {
                                width: parent.width
                                height: 1
                                color: root.theme.themeSoftLine
                            }

                            Text {
                                text: root.bandAt(jointBandItem.modelData).description
                                color: root.theme.themeMuted
                                wrapMode: Text.WordWrap
                                width: parent.width
                                font.pixelSize: 12
                            }
                        }
                    }
                }
            }
        }
    }
}
