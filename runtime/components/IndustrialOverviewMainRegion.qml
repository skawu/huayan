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
        width: 1036
        height: 330
        radius: 18
        color: "#0a1823"
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 44
        y: 94
        width: 1004
        height: 302
        radius: 14
        color: "#081520"
        border.width: 1
        border.color: root.theme.themeSoftLine
        opacity: 0.95
    }

    Repeater {
        model: 4

        delegate: Rectangle {
            required property int index
            x: 92 + index * 228
            y: 118
            width: 1
            height: 264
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
        x: 92
        y: 170
        width: 308
        height: 84
        title: "Yard Mainline"
        statusText: "Running"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialEquipmentBlock {
        x: 420
        y: 148
        width: 196
        height: 132
        title: "Crusher Hub"
        subtitle: "Auto dispatch"
        state: "normal"
        panelColor: "#12273a"
        lineColor: root.theme.themeLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    Item {
        x: 652
        y: 164
        width: 206
        height: 106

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
            fromPoint: Qt.point(12, 66)
            toPoint: Qt.point(194, 66)
            lineColor: root.theme.themeAccent
            thickness: 7
        }
    }

    IndustrialComponents.IndustrialSiloUnit {
        x: 884
        y: 118
        width: 186
        height: 214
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
        x: 1088
        y: 136
        width: 184
        height: 102
        title: "Substation"
        value: "Healthy"
        toneColor: root.theme.themeSuccess
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialStatusCard {
        x: 1288
        y: 136
        width: 184
        height: 102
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
