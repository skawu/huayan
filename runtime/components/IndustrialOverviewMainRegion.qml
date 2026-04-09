pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialRegionPanel {
    id: root

    property var theme
    property var overviewCards: []

    title: "Main Monitoring Region"
    subtitle: "Whole-plant posture / dispatch center / storage and utility command focus"
    panelColor: root.theme.themeSurfaceDeep
    lineColor: root.theme.themeLine
    accentColor: root.theme.themeAccentSoft
    textColor: root.theme.themeText
    mutedTextColor: root.theme.themeMuted

    Rectangle {
        x: 0
        y: 0
        width: parent.width
        height: 456
        radius: 18
        color: root.theme.themeSurfaceAlt
        border.width: 1
        border.color: root.theme.themeSoftLine
    }

    Rectangle {
        x: 24
        y: 24
        width: parent.width - 48
        height: 34
        radius: 10
        color: "#0f2331"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 16

            Text { text: "OVERVIEW-01"; color: root.theme.themeAccent; font.pixelSize: 11; font.bold: true }
            Text { text: "Mainline / Storage / Dispatch / Utility"; color: root.theme.themeMuted; font.pixelSize: 11 }
            Text { text: "Command center posture"; color: root.theme.themeText; font.pixelSize: 11; font.bold: true }
        }
    }

    Rectangle {
        x: 28
        y: 80
        width: 1116
        height: 352
        radius: 18
        color: "#0a1823"
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 44
        y: 94
        width: 1084
        height: 324
        radius: 14
        color: "#081520"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.95
    }

    Rectangle {
        x: 370
        y: 112
        width: 368
        height: 212
        radius: 22
        color: "#0b1c29"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.99
    }

    Rectangle {
        x: 392
        y: 132
        width: 324
        height: 170
        radius: 18
        color: "#102638"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.94
    }

    Rectangle {
        x: 762
        y: 126
        width: 216
        height: 214
        radius: 16
        color: "#0d1d2b"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.94
    }

    Repeater {
        model: 4

        delegate: Rectangle {
            required property int index
            x: 118 + index * 236
            y: 120
            width: 1
            height: 292
            color: root.theme.themeSoftLine
            opacity: 0.26
        }
    }

    Repeater {
        model: [
            { title: "CONVEYING MAINLINE", x: 56, y: 92 },
            { title: "STORAGE AND DISPATCH", x: 612, y: 92 },
            { title: "UTILITY AND SAFETY", x: 1160, y: 92 }
        ]

        delegate: Rectangle {
            id: sectionLabel
            required property var modelData
            x: sectionLabel.modelData.x
            y: sectionLabel.modelData.y
            width: 182
            height: 24
            radius: 8
            color: "#10283a"
            border.width: 1
            border.color: root.theme.themeLine

            Text {
                anchors.centerIn: parent
                text: sectionLabel.modelData.title
                color: root.theme.themeText
                font.pixelSize: 10
                font.bold: true
            }
        }
    }

    Rectangle {
        x: 480
        y: 116
        width: 148
        height: 20
        radius: 7
        color: "#113148"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Text {
            anchors.centerIn: parent
            text: "COMMAND CENTER"
            color: root.theme.themeAccent
            font.pixelSize: 10
            font.bold: true
        }
    }

    Rectangle {
        x: 280
        y: 204
        width: 92
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.7
    }

    Rectangle {
        x: 738
        y: 204
        width: 64
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.7
    }

    IndustrialComponents.IndustrialConveyorSegment {
        x: 92
        y: 176
        width: 306
        height: 82
        title: "Yard Mainline"
        statusText: "Running"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialEquipmentBlock {
        x: 438
        y: 150
        width: 232
        height: 146
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 684
        y: 170
        width: 250
        height: 132

        Rectangle {
            x: 0
            y: 6
            width: 154
            height: 24
            radius: 8
            color: "#0f2331"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Text {
                anchors.centerIn: parent
                text: "Dispatch Link"
                color: root.theme.themeMuted
                font.pixelSize: 10
                font.bold: true
            }
        }

        IndustrialComponents.IndustrialFlowConnector {
            anchors.fill: parent
            fromPoint: Qt.point(12, 82)
            toPoint: Qt.point(232, 82)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    Rectangle {
        x: 648
        y: 310
        width: 326
        height: 30
        radius: 10
        color: "#0f2434"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 10

            Text { text: "CENTER WATCH"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Dispatch / storage / utility command remains centered"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSiloUnit {
        x: 980
        y: 120
        width: 202
        height: 224
        title: "Storage Bin A"
        valueText: "72%"
        levelRatio: 0.72
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialStatusCard {
        x: 1206
        y: 144
        width: 158
        height: 106
        title: "Substation"
        value: "Healthy"
        toneColor: root.theme.themeSuccess
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialStatusCard {
        x: 1378
        y: 144
        width: 160
        height: 106
        title: "Safety Chain"
        value: "2 Inspections"
        toneColor: root.theme.themeWarning
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Repeater {
        model: root.overviewCards

        delegate: Rectangle {
            id: overviewCard
            required property var modelData
            x: overviewCard.modelData.x
            y: overviewCard.modelData.y
            width: overviewCard.modelData.w
            height: overviewCard.modelData.h
            radius: 12
            color: "#0c1824"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 5

                Row {
                    spacing: 8

                    Rectangle {
                        width: 8
                        height: 18
                        radius: 4
                        color: overviewCard.modelData.tone
                    }

                    Text {
                        text: overviewCard.modelData.title
                        color: root.theme.themeMuted
                        font.pixelSize: 11
                        font.bold: true
                    }
                }

                Text {
                    text: overviewCard.modelData.value
                    color: root.theme.themeText
                    font.pixelSize: 18
                    font.bold: true
                }

                Text {
                    text: overviewCard.modelData.note || ""
                    color: root.theme.themeMuted
                    font.pixelSize: 10
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
