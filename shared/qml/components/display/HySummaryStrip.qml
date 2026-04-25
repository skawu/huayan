pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property var items: []
    property real blockSpacing: 16
    property color panelColor: "#0b1722"
    property color lineColor: "#214767"
    property color blockColor: "#102637"
    property color blockLineColor: "#17364d"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"
    readonly property var normalizedItems: normalizeItems(items)

    function normalizeItems(inputItems) {
        if (Array.isArray(inputItems)) {
            return inputItems
        }
        if (inputItems && Array.isArray(inputItems.items)) {
            return inputItems.items
        }
        if (inputItems && Array.isArray(inputItems.entries)) {
            return inputItems.entries
        }
        return []
    }

    radius: 20
    color: panelColor
    border.width: 1
    border.color: lineColor

    Row {
        anchors.fill: parent
        anchors.margins: 18
        spacing: root.blockSpacing

        Repeater {
            model: root.normalizedItems

            delegate: Rectangle {
                id: summaryBlock

                required property var modelData

                width: (parent.width - root.blockSpacing * (root.normalizedItems.length - 1)) / Math.max(root.normalizedItems.length, 1)
                height: parent.height
                radius: 16
                color: root.blockColor
                border.width: 1
                border.color: root.blockLineColor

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
                            color: summaryBlock.modelData.tone ? summaryBlock.modelData.tone : "#4eb2ff"
                        }

                        Text {
                            text: summaryBlock.modelData.title ? summaryBlock.modelData.title : "Summary"
                            color: root.textColor
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: root.blockLineColor
                    }

                    Text {
                        text: summaryBlock.modelData.description ? summaryBlock.modelData.description : "--"
                        color: root.mutedTextColor
                        wrapMode: Text.WordWrap
                        width: parent.width
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
