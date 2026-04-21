pragma ComponentBehavior: Bound

import QtQuick
import "../qml/theme" as Theme

Item {
    id: root

    property var theme
    property var summaryItems: []
    property var tokens: Theme.HyDesignTokens {}

    Rectangle {
        anchors.fill: parent
        radius: root.tokens.radiusXl
        color: root.tokens.colorBgBase
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorder
    }

    Rectangle {
        x: root.tokens.spaceLg
        y: root.tokens.spaceXl + root.tokens.spaceLg
        width: parent.width - root.tokens.spaceLg * 2
        height: parent.height - root.tokens.spaceXl * 2 - root.tokens.spaceLg
        radius: root.tokens.radiusLg
        color: root.tokens.colorBgPanel
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft
        opacity: root.tokens.opacityEmphasisLow
    }

    Rectangle {
        x: root.tokens.spaceLg + root.tokens.spaceSm
        y: root.tokens.spaceXl + root.tokens.spaceSm
        width: parent.width - root.tokens.spaceLg * 2 - root.tokens.spaceSm * 2
        height: 2
        radius: 1
        color: root.tokens.colorBorderSoft
        opacity: root.tokens.opacityEmphasisLow
    }

    Rectangle {
        x: root.tokens.spaceMd
        y: root.tokens.spaceSm
        width: parent.width - root.tokens.spaceMd * 2
        height: 24
        radius: root.tokens.radiusSm
        color: root.tokens.colorBgPanelAlt
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: root.tokens.spaceMd
            spacing: root.tokens.spaceLg

            Text { text: "OPERATIONS BAND"; color: root.tokens.colorAccent; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "Production / Storage / Alarm / Notes"; color: root.tokens.colorTextSecondary; font.pixelSize: root.tokens.fontXs }
        }
    }

    Row {
        x: root.tokens.spaceLg
        y: root.tokens.spaceXl + root.tokens.spaceLg + root.tokens.spaceSm
        width: parent.width - root.tokens.spaceLg * 2
        height: parent.height - root.tokens.spaceXl - root.tokens.spaceLg * 2 - root.tokens.spaceSm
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
                    y: root.tokens.spaceSm
                    width: 1
                    height: parent.height - root.tokens.spaceLg
                    color: root.tokens.colorBorderSoft
                    opacity: root.tokens.opacityEmphasisLow
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: root.tokens.spaceMd
                    anchors.leftMargin: summaryColumn.index > 0 ? root.tokens.spaceMd + root.tokens.spaceSm : root.tokens.spaceMd
                    spacing: root.tokens.spaceSm

                    Row {
                        spacing: root.tokens.spaceSm

                        Rectangle {
                            width: 8
                            height: 18
                            radius: root.tokens.radiusSm
                            color: summaryColumn.modelData.tone
                        }

                        Text {
                            text: summaryColumn.modelData.title
                            color: root.tokens.colorTextPrimary
                            font.pixelSize: root.tokens.fontMd
                            font.bold: true
                        }
                    }

                    Text {
                        text: summaryColumn.modelData.description
                        color: root.tokens.colorTextSecondary
                        width: parent.width
                        wrapMode: Text.WordWrap
                        font.pixelSize: root.tokens.fontSm
                    }
                }
            }
        }
    }
}
