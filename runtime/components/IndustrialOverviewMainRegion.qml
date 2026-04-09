pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialRegionPanel {
    id: root

    property var theme
    property var overviewCards: []

    title: "Main Monitoring Region"
    subtitle: "Whole-plant area posture / conveying overview / storage and utility snapshots"
    panelColor: root.theme.themeSurfaceDeep
    lineColor: root.theme.themeLine
    accentColor: root.theme.themeAccentSoft
    textColor: root.theme.themeText
    mutedTextColor: root.theme.themeMuted

    Rectangle {
        x: 0
        y: 0
        width: parent.width
        height: 430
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
            Text { text: "Whole-plant posture"; color: root.theme.themeText; font.pixelSize: 11; font.bold: true }
        }
    }

    Rectangle {
        x: 28
        y: 80
        width: 964
        height: 316
        radius: 18
        color: "#0a1823"
        border.width: 1
        border.color: root.theme.themeLine
    }

    Repeater {
        model: 4

        delegate: Rectangle {
            required property int index
            x: 70 + index * 220
            y: 112
            width: 1
            height: 252
            color: root.theme.themeSoftLine
            opacity: 0.38
        }
    }

    Repeater {
        model: [
            { title: "CONVEYING MAINLINE", x: 56, y: 92 },
            { title: "STORAGE AND DISPATCH", x: 550, y: 92 },
            { title: "UTILITY AND SAFETY", x: 1050, y: 92 }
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

    IndustrialComponents.IndustrialConveyorSegment {
        x: 88
        y: 162
        width: 272
        height: 78
        title: "Yard Mainline"
        statusText: "Running"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialEquipmentBlock {
        x: 388
        y: 142
        width: 186
        height: 122
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 602
        y: 164
        width: 182
        height: 92

        Rectangle {
            x: 0
            y: 6
            width: 132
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
            fromPoint: Qt.point(10, 58)
            toPoint: Qt.point(170, 58)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    IndustrialComponents.IndustrialSiloUnit {
        x: 786
        y: 124
        width: 176
        height: 206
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
        x: 1034
        y: 138
        width: 210
        height: 98
        title: "Substation"
        value: "Healthy"
        toneColor: root.theme.themeSuccess
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialStatusCard {
        x: 1262
        y: 138
        width: 210
        height: 98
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
            radius: 14
            color: "#0b1722"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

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
            }
        }
    }
}
