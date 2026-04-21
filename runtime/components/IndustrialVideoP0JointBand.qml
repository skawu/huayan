pragma ComponentBehavior: Bound

import QtQuick
import "../qml/theme" as Theme

Item {
    id: root

    property var theme
    property var items: []
    property var tokens: Theme.HyDesignTokens {}

    function bandAt(index) {
        return index < root.items.length ? root.items[index] : { title: "", tone: root.tokens.colorAccent, description: "" }
    }

    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        radius: root.tokens.radiusXl
        color: root.tokens.colorBgBase
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorder

        Column {
            anchors.fill: parent
            anchors.margins: root.tokens.spaceLg
            spacing: root.tokens.spaceMd

            Rectangle {
                width: parent.width
                height: 30
                radius: root.tokens.radiusMd
                color: root.tokens.colorBgPanel
                border.width: root.tokens.borderThin
                border.color: root.tokens.colorBorderSoft

                Row {
                    anchors.fill: parent
                    anchors.margins: root.tokens.spaceMd
                    spacing: root.tokens.spaceLg

                    Text {
                        text: "JOINT MONITOR BAND"
                        color: root.tokens.colorTextPrimary
                        font.pixelSize: root.tokens.fontSm
                        font.bold: true
                    }

                    Text {
                        text: "dispatch / alarm focus / field watch / shift notes"
                        color: root.tokens.colorTextSecondary
                        font.pixelSize: root.tokens.fontSm
                    }
                }
            }

            Row {
                width: parent.width
                height: parent.height - 42
                spacing: root.tokens.spaceMd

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
                            radius: root.tokens.radiusLg
                            color: jointBandItem.index === 0 ? root.tokens.colorBgPanelAlt : root.tokens.colorBgPanel
                            border.width: root.tokens.borderThin
                            border.color: root.tokens.colorBorderSoft
                        }

                        Column {
                            anchors.fill: parent
                            anchors.margins: root.tokens.spaceMd
                            spacing: root.tokens.spaceSm

                            Row {
                                spacing: root.tokens.spaceSm

                                Rectangle {
                                    width: 8
                                    height: 18
                                    radius: root.tokens.radiusSm
                                    color: root.bandAt(jointBandItem.modelData).tone
                                }

                                Text {
                                    text: root.bandAt(jointBandItem.modelData).title
                                    color: root.tokens.colorTextPrimary
                                    font.pixelSize: root.tokens.fontMd
                                    font.bold: true
                                }
                            }

                            Rectangle {
                                width: parent.width
                                height: 1
                                color: root.tokens.colorBorderSoft
                            }

                            Text {
                                text: root.bandAt(jointBandItem.modelData).description
                                color: root.tokens.colorTextSecondary
                                wrapMode: Text.WordWrap
                                width: parent.width
                                font.pixelSize: root.tokens.fontSm
                            }
                        }
                    }
                }
            }
        }
    }
}
