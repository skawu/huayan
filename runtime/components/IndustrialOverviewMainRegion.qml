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
            Text { text: "Whole-plant posture"; color: root.theme.themeText; font.pixelSize: 11; font.bold: true }
        }
    }

    Rectangle {
        x: 28
        y: 80
        width: 1068
        height: 344
        radius: 18
        color: "#0a1823"
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 44
        y: 94
        width: 1036
        height: 316
        radius: 14
        color: "#081520"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.95
    }

    Rectangle {
        x: 392
        y: 126
        width: 312
        height: 178
        radius: 16
        color: "#0d1f2d"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.98
    }

    Rectangle {
        x: 410
        y: 144
        width: 274
        height: 142
        radius: 12
        color: "#102638"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.9
    }

    Rectangle {
        x: 722
        y: 126
        width: 188
        height: 206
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
            x: 102 + index * 228
            y: 120
            width: 1
            height: 276
            color: root.theme.themeSoftLine
            opacity: 0.38
        }
    }

    Repeater {
        model: [
            { title: "CONVEYING MAINLINE", x: 56, y: 92 },
            { title: "STORAGE AND DISPATCH", x: 576, y: 92 },
            { title: "UTILITY AND SAFETY", x: 1096, y: 92 }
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
        x: 92
        y: 178
        width: 296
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
        x: 434
        y: 154
        width: 214
        height: 138
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 670
        y: 178
        width: 206
        height: 112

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
            fromPoint: Qt.point(12, 72)
            toPoint: Qt.point(194, 72)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    Rectangle {
        x: 630
        y: 304
        width: 284
        height: 28
        radius: 10
        color: "#0f2434"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 10

            Text { text: "CENTER WATCH"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Dispatch / storage / utility pressure stays in focus"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSiloUnit {
        x: 902
        y: 122
        width: 184
        height: 220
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
        x: 1114
        y: 144
        width: 174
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
        x: 1302
        y: 144
        width: 188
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
            radius: 14
            color: "#0b1722"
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
