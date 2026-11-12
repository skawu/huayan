pragma ComponentBehavior: Bound

import QtQuick
import "../common" as CommonComponents
import "../process" as ProcessComponents

import "../../theme" as Theme
CommonComponents.HyIndustrialRegionPanel {
    property var tokens: Theme.HyDesignTokens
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
        color: tokens.pageSurfaceRaised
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
        color: tokens.pageSurfaceDeep
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 44
        y: 94
        width: 1116
        height: 332
        radius: 14
        color: tokens.pageSurfaceDeep
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.95
    }

    Rectangle {
        x: 352
        y: 108
        width: 456
        height: 234
        radius: 24
        color: tokens.pageSurfaceDeep
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 1.0
    }

    Rectangle {
        x: 382
        y: 126
        width: 392
        height: 192
        radius: 18
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.96
    }

    Rectangle {
        x: 854
        y: 126
        width: 174
        height: 214
        radius: 16
        color: tokens.colorBgBase
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.84
    }

    Repeater {
        model: 4

        delegate: Rectangle {
            required property int index
            x: 132 + index * 248
            y: 120
            width: 1
            height: 300
            color: root.theme.themeSoftLine
            opacity: 0.16
        }
    }

    Repeater {
        model: [
            { title: "CONVEYING MAINLINE", x: 56, y: 92 },
            { title: "STORAGE AND DISPATCH", x: 682, y: 92 },
            { title: "UTILITY AND SAFETY", x: 1238, y: 92 }
        ]

        delegate: Rectangle {
            id: sectionLabel
            required property var modelData
            x: sectionLabel.modelData.x
            y: sectionLabel.modelData.y
            width: 182
            height: 24
            radius: 8
            color: tokens.pageSurfaceRaised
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
        x: 502
        y: 116
        width: 156
        height: 22
        radius: 7
        color: tokens.colorBorderSoft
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
        x: 250
        y: 204
        width: 124
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.78
    }

    Rectangle {
        x: 806
        y: 204
        width: 88
        height: 4
        radius: 2
        color: root.theme.themeAccent
        opacity: 0.78
    }

    ProcessComponents.HyIndustrialConveyorSegment {
        x: 92
        y: 176
        width: 266
        height: 82
        title: "Yard Mainline"
        statusText: "Running"
        state: "normal"
        panelColor: tokens.pageSurfaceRaised
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    ProcessComponents.HyIndustrialEquipmentBlock {
        x: 454
        y: 148
        width: 256
        height: 152
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: tokens.pageSurfaceRaised
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 738
        y: 170
        width: 278
        height: 132

        Rectangle {
            x: 0
            y: 6
            width: 154
            height: 24
            radius: 8
            color: tokens.pageSurfaceRaised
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

        ProcessComponents.HyIndustrialFlowConnector {
            anchors.fill: parent
            fromPoint: Qt.point(12, 82)
            toPoint: Qt.point(262, 82)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    Rectangle {
        x: 650
        y: 316
        width: 404
        height: 32
        radius: 10
        color: tokens.pageSurfaceRaised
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

    ProcessComponents.HyIndustrialSiloUnit {
        x: 1048
        y: 120
        width: 174
        height: 224
        title: "Storage Bin A"
        valueText: "72%"
        levelRatio: 0.72
        state: "normal"
        panelColor: tokens.pageSurfaceRaised
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    CommonComponents.IndustrialStatusCard {
        x: 1248
        y: 144
        width: 142
        height: 106
        title: "Substation"
        value: "Healthy"
        toneColor: root.theme.themeSuccess
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    CommonComponents.IndustrialStatusCard {
        x: 1398
        y: 144
        width: 140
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
            color: tokens.pageSurfaceDeep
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
