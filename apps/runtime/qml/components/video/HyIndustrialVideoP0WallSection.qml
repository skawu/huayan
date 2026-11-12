pragma ComponentBehavior: Bound

import QtQuick
import "../common" as CommonComponents

import "../../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    property var theme
    property var tiles: []

    function tileAt(index) {
        return index < root.tiles.length ? root.tiles[index] : { title: "", statusText: "", footerText: "", state: "offline" }
    }

    anchors.fill: parent

    CommonComponents.IndustrialPanelSurface {
        anchors.fill: parent
        title: "Joint Video Wall"
        subtitle: "line watch / crusher watch / split watch / dispatch coordination"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        Rectangle {
            width: parent.width
            height: 34
            radius: 12
            color: tokens.pageSurfaceDeep
            border.width: 1
            border.color: root.theme.themeSoftLine

            Row {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 18

                Repeater {
                    model: [
                        { tag: "PRIMARY", note: "crusher / transfer / reclaim" },
                        { tag: "ROUTE", note: "dispatch gate / lane status" },
                        { tag: "COVERAGE", note: "6 feeds / 1 joint command wall" }
                    ]

                    delegate: Row {
                        id: wallMetaItem
                        required property var modelData
                        required property int index
                        spacing: 8

                        Rectangle {
                            width: 8
                            height: 8
                            radius: 4
                            anchors.verticalCenter: parent.verticalCenter
                            color: wallMetaItem.index === 0 ? root.theme.themeWarning : root.theme.themeAccent
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: wallMetaItem.modelData.tag + "  " + wallMetaItem.modelData.note
                            color: root.theme.themeMuted
                            font.pixelSize: 11
                            font.bold: wallMetaItem.index === 0
                        }
                    }
                }
            }
        }

        Item {
            width: parent.width
            height: 548

            HyIndustrialVideoTile {
                x: 0
                y: 0
                width: 820
                height: 260
                title: root.tileAt(0).title
                statusText: root.tileAt(0).statusText
                footerText: root.tileAt(0).footerText
                state: root.tileAt(0).state
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            HyIndustrialVideoTile {
                x: 0
                y: 280
                width: 820
                height: 268
                title: root.tileAt(2).title
                statusText: root.tileAt(2).statusText
                footerText: root.tileAt(2).footerText
                state: root.tileAt(2).state
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            HyIndustrialVideoTile {
                x: 842
                y: 0
                width: 540
                height: 230
                title: root.tileAt(1).title
                statusText: root.tileAt(1).statusText
                footerText: root.tileAt(1).footerText
                state: root.tileAt(1).state
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            HyIndustrialVideoTile {
                x: 842
                y: 248
                width: 260
                height: 170
                title: root.tileAt(3).title
                statusText: root.tileAt(3).statusText
                footerText: root.tileAt(3).footerText
                state: root.tileAt(3).state
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            HyIndustrialVideoTile {
                x: 1122
                y: 248
                width: 260
                height: 170
                title: root.tileAt(4).title
                statusText: root.tileAt(4).statusText
                footerText: root.tileAt(4).footerText
                state: root.tileAt(4).state
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            Rectangle {
                x: 842
                y: 438
                width: 540
                height: 110
                radius: 16
                color: tokens.pageSurfaceDeep
                border.width: 1
                border.color: root.theme.themeSoftLine

                Row {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 14

                    Image {
                        width: 54
                        height: 54
                        anchors.verticalCenter: parent.verticalCenter
                        source: "qrc:/assets/primitives/devices/material/device-camera-node.svg"
                        fillMode: Image.PreserveAspectFit
                    }

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 4

                        Text {
                            text: root.tileAt(5).title
                            color: root.theme.themeText
                            font.pixelSize: 16
                            font.bold: true
                        }

                        Text {
                            text: root.tileAt(5).footerText
                            color: root.theme.themeMuted
                            font.pixelSize: 11
                        }

                        Text {
                            text: "JOINT WATCH  " + root.tileAt(5).statusText
                            color: root.tileAt(5).state === "offline" ? tokens.pageTextMutedAlt : root.theme.themeAccent
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }
                }
            }
        }
    }
}
