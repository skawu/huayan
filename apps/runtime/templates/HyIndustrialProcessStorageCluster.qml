pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/process" as ProcessComponents

Item {
    id: storageClusterRoot

            ProcessComponents.HyIndustrialSiloUnit {
                x: 1248
                y: 44
                title: "Silo A"
                valueText: "64%"
                levelRatio: 0.64
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            Rectangle {
                x: 1286
                y: 210
                width: 34
                height: 16
                radius: 6
                color: "#112b3d"
                border.width: 1
                border.color: theme.themeSuccess
            }

            Rectangle {
                x: 1286
                y: 386
                width: 34
                height: 16
                radius: 6
                color: "#112b3d"
                border.width: 1
                border.color: theme.themeWarning
            }

            Rectangle {
                x: 1236
                y: 430
                width: 188
                height: 28
                radius: 12
                color: "#0d2030"
                border.width: 1
                border.color: theme.themeSoftLine
                opacity: 0.88
            }

            Rectangle {
                x: 1238
                y: 454
                width: 194
                height: 214
                radius: 16
                color: "#08131d"
                border.width: 1
                border.color: "#17394f"
                opacity: 0.22
            }

            Rectangle {
                x: 1294
                y: 434
                width: 18
                height: 20
                radius: 5
                color: "#143347"
                border.width: 1
                border.color: theme.themeSuccess
            }

            Rectangle {
                x: 1294
                y: 610
                width: 18
                height: 20
                radius: 5
                color: "#143347"
                border.width: 1
                border.color: theme.themeWarning
            }

            Rectangle {
                x: 1312
                y: 438
                width: 54
                height: 8
                radius: 4
                color: "#17394f"
                border.width: 1
                border.color: theme.themeLine
            }

            Rectangle {
                x: 1372
                y: 438
                width: 28
                height: 16
                radius: 6
                color: "#17364c"
                border.width: 1
                border.color: theme.themeAccent
            }

            Rectangle {
                x: 1312
                y: 614
                width: 54
                height: 8
                radius: 4
                color: "#17394f"
                border.width: 1
                border.color: theme.themeLine
            }

            Rectangle {
                x: 1372
                y: 614
                width: 28
                height: 16
                radius: 6
                color: "#17364c"
                border.width: 1
                border.color: theme.themeWarning
            }

            Rectangle {
                x: 1252
                y: 650
                width: 156
                height: 20
                radius: 10
                color: "#0f2233"
                border.width: 1
                border.color: theme.themeSoftLine
            }

            Rectangle {
                x: 1244
                y: 638
                width: 176
                height: 58
                radius: 12
                color: "#0b1b28"
                border.width: 1
                border.color: "#21425f"
                opacity: 0.44
            }

            Rectangle {
                x: 1280
                y: 666
                width: 26
                height: 18
                radius: 5
                color: "#16364c"
                border.width: 1
                border.color: theme.themeSuccess
            }

            Rectangle {
                x: 1342
                y: 666
                width: 26
                height: 18
                radius: 5
                color: "#16364c"
                border.width: 1
                border.color: theme.themeWarning
            }

            Rectangle {
                x: 1256
                y: 690
                width: 160
                height: 16
                radius: 8
                color: "#102638"
                border.width: 1
                border.color: "#1d4564"
                opacity: 0.92
            }

            ProcessComponents.HyIndustrialSiloUnit {
                x: 1248
                y: 220
                title: "Silo B"
                valueText: "48%"
                levelRatio: 0.48
                state: "stopped"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            CommonComponents.IndustrialStatusLight { x: 242; y: 118; label: "CV-01"; state: "normal"; showLabel: true; textColor: theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 612; y: 118; label: "CV-02"; state: "normal"; showLabel: true; textColor: theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 930; y: 116; label: "Crusher"; state: "normal"; showLabel: true; textColor: theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 930; y: 246; label: "Feeder"; state: "stopped"; showLabel: true; textColor: theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 1160; y: 132; label: "Route A"; state: "normal"; showLabel: true; textColor: theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 1160; y: 282; label: "Route B"; state: "stopped"; showLabel: true; textColor: theme.themeText }

            Rectangle {
                x: 154
                y: 170
                width: 736
                height: 46
                radius: 10
                color: "#06111a"
                border.width: 1
                border.color: "#173c58"
                opacity: 0.84
            }

            Repeater {
                model: [
                    { x: 172, label: "MAINLINE INFEED", value: "CV-01" },
                    { x: 402, label: "PRIMARY REDUCTION", value: "CR-01" },
                    { x: 604, label: "DISPATCH SPEED", value: "4.8 m/s" },
                    { x: 804, label: "FEED GATE", value: "FG-01" }
                ]

                delegate: Column {
                    id: processMetricTag
                    required property var modelData
                    x: modelData.x
                    y: 178
                    spacing: 1

                    Text { text: processMetricTag.modelData.label; color: "#6fa6c7"; font.pixelSize: 9; font.bold: true }
                    Text { text: processMetricTag.modelData.value; color: theme.themeText; font.pixelSize: 12; font.bold: true }
                }
            }

            Rectangle {
                x: 900
                y: 286
                width: 324
                height: 62
                radius: 12
                color: "#0f2030"
                border.width: 1
                border.color: theme.themeAccent

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "ROUTE LOGIC"; color: theme.themeText; font.pixelSize: 13; font.bold: true }
                    Text { text: "Transfer chute dispatches to Silo A on load balance; Route B remains maintenance standby."; color: theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Rectangle {
                x: 1234
                y: 286
                width: 180
                height: 62
                radius: 12
                color: "#0b1c29"
                border.width: 1
                border.color: theme.themeSoftLine

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "RECLAIM STATUS"; color: theme.themeText; font.pixelSize: 12; font.bold: true }
                    Text { text: "Silo A reclaim ready / Silo B standby"; color: theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Rectangle {
                x: 1208
                y: 692
                width: 212
                height: 24
                radius: 10
                color: "#08141f"
                border.width: 1
                border.color: theme.themeAccentSoft
                opacity: 0.88

                Text {
                    anchors.centerIn: parent
                    text: "RECLAIM / DISCHARGE HEADER"
                    color: theme.themeText
                    font.pixelSize: 10
                    font.bold: true
                }
            }
}
