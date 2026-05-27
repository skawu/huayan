pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property var items: []
    property real blockSpacing: 16
    property color panelColor: ThemeTokens.colorBgSurface
    property color lineColor: ThemeTokens.colorBorder
    property color blockColor: ThemeTokens.colorBgPanel
    property color blockLineColor: ThemeTokens.colorBorder
    property color textColor: ThemeTokens.colorTextPrimary
    property color mutedTextColor: ThemeTokens.colorTextSecondary
    readonly property var normalizedItems: normalizeItems(items)

    function normalizeItems(inputItems) {
        if (Array.isArray(inputItems))
            return inputItems
        if (inputItems && Array.isArray(inputItems.items))
            return inputItems.items
        if (inputItems && Array.isArray(inputItems.entries))
            return inputItems.entries
        return []
    }

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    Row {
        anchors.fill: parent
        anchors.margins: 16
        spacing: root.blockSpacing

        Repeater {
            model: root.normalizedItems

            delegate: Rectangle {
                id: summaryBlock
                required property var modelData
                property color itemTone: modelData.tone ? modelData.tone : ThemeTokens.colorAccent

                width: (parent.width - root.blockSpacing * (root.normalizedItems.length - 1))
                       / Math.max(root.normalizedItems.length, 1)
                height: parent.height
                radius: 10
                color: root.blockColor
                border.width: 1
                border.color: root.blockLineColor

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    height: 3
                    radius: 2
                    color: itemTone
                    anchors.topMargin: 6
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6

                    Row {
                        spacing: 8

                        Rectangle {
                            width: 8
                            height: 18
                            radius: 3
                            color: itemTone
                        }

                        Text {
                            text: modelData.title ? modelData.title : "Summary"
                            color: root.textColor
                            font.pixelSize: 14
                            font.family: ThemeTokens.fontHeading
                            font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: root.blockLineColor
                    }

                    Text {
                        text: modelData.description ? modelData.description : "--"
                        color: root.mutedTextColor
                        wrapMode: Text.WordWrap
                        width: parent.width
                        font.pixelSize: 12
                        font.family: ThemeTokens.fontBody
                        lineHeight: 1.4
                        maximumLineCount: 3
                        elide: Text.ElideRight
                    }

                    Text {
                        text: modelData.count !== undefined ? modelData.count + " 项" : ""
                        color: itemTone
                        font.pixelSize: 11
                        font.family: ThemeTokens.fontBody
                        font.bold: true
                        visible: modelData.count !== undefined
                    }
                }
            }
        }
    }
}
