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
        width: 1148
        height: 360
        radius: 18
        color: "#0a1823"
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 44
        y: 94
        width: 1116
        height: 332
        radius: 14
        color: "#081520"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.95
    }

    Rectangle {
        x: 352
        y: 108
        width: 420
        height: 226
        radius: 24
        color: "#0a1a27"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 1.0
    }

    Rectangle {
        x: 382
        y: 126
        width: 360
        height: 184
        radius: 18
        color: "#102638"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.96
    }

    Rectangle {
        x: 816
        y: 126
        width: 198
        height: 214
        radius: 16
        color: "#0c1b28"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.9
    }

    Repeater {
        model: 4

        delegate: Rectangle {
            required property int index
            x: 126 + index * 244
            y: 120
            width: 1
            height: 300
            color: root.theme.themeSoftLine
            opacity: 0.2
        }
    }

    Repeater {
        model: [
            { title: "CONVEYING MAINLINE", x: 56, y: 92 },
            { title: "STORAGE AND DISPATCH", x: 648, y: 92 },
            { title: "UTILITY AND SAFETY", x: 1204, y: 92 }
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
        x: 486
        y: 116
        width: 156
        height: 22
        radius: 7
        color: "#113148"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Text {
            anchors.centerIn: parent
            text: "CENTRAL COMMAND"
            color: root.theme.themeAccent
            font.pixelSize: 10
            font.bold: true
        }
    }

    Rectangle {
        x: 266
        y: 204
        width: 108
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.78
    }

    Rectangle {
        x: 770
        y: 204
        width: 76
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.78
    }

    IndustrialComponents.IndustrialConveyorSegment {
        x: 92
        y: 176
        width: 284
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
        x: 442
        y: 148
        width: 244
        height: 152
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 714
        y: 170
        width: 266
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
            toPoint: Qt.point(248, 82)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    Rectangle {
        x: 636
        y: 316
        width: 372
        height: 32
        radius: 10
        color: "#0f2434"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 10

            Text { text: "CENTER WATCH"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Dispatch / storage / utility command remains the primary posture"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSiloUnit {
        x: 1016
        y: 120
        width: 188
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
        x: 1226
        y: 144
        width: 150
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
        x: 1388
        y: 144
        width: 148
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
