pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Line", value: "A-01", tone: root.theme.themeAccent },
        { title: "Route", value: "Silo A", tone: root.theme.themeSuccess },
        { title: "Alert", value: "01", tone: root.theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 238, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: root.theme.themeAccent },
        { x: 290, y: 134, w: 238, h: 126, title: "Crusher Load", value: "76", unit: "%", tone: root.theme.themeWarning },
        { x: 544, y: 134, w: 238, h: 126, title: "Storage Level", value: "64.2", unit: "%", tone: root.theme.themeSuccess },
        { x: 798, y: 134, w: 238, h: 126, title: "Mainline Speed", value: "4.8", unit: "m/s", tone: root.theme.themeAccent }
    ]
    readonly property var summaryCards: [
        { title: "Dispatch Route", value: "Mainline -> Silo A", tone: root.theme.themeAccent },
        { title: "Crusher Health", value: "Nominal", tone: root.theme.themeSuccess },
        { title: "Transfer Chute", value: "Inspection", tone: root.theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:26  CV-02 drive current stable at 91 A", tone: root.theme.themeAccent },
        { line: "18:28  Crusher feed moisture trending high", tone: root.theme.themeWarning },
        { line: "18:31  Route B diverted for maintenance hold", tone: root.theme.themeDanger },
        { line: "18:33  Silo A ready for reclaim dispatch", tone: root.theme.themeSuccess }
    ]
    readonly property var processSectionMarkers: [
        { x: 34, label: "01  SOURCE YARD" },
        { x: 350, label: "02  CRUSHING AND MAIN CONVEYING" },
        { x: 834, label: "03  TRANSFER AND STORAGE ROUTING" }
    ]
    readonly property var summaryStripItems: [
        { title: "Replica Focus", tone: root.theme.themeAccent, description: "P0 page prioritizes real device semantics, route logic, and dense industrial framing." },
        { title: "Mainline Logic", tone: root.theme.themeSuccess, description: "Raw bin -> belt -> crusher -> mainline -> chute split -> storage routing." },
        { title: "Operator Checks", tone: root.theme.themeWarning, description: "State lights, chute condition, crusher load, and route notes stay visible on one screen." },
        { title: "V1 Goal", tone: root.theme.themeAccent, description: "This page is the first path toward one-to-one replication of the owner reference screens." }
    ]

    anchors.fill: parent

    IndustrialComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 88
        title: "P0 MAINLINE CONVEYING CONTROL"
        subtitle: "Coal feed / crushing / transfer chute / silo routing"
        statusItems: root.headerStatuses
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccent
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
        statusPanelColor: root.theme.themeSurfaceAlt
        statusLineColor: root.theme.themeSoftLine
    }

    Repeater {
        model: root.metricCards

        delegate: IndustrialComponents.IndustrialMetricCard {
            required property var modelData
            x: modelData.x
            y: modelData.y
            width: modelData.w
            height: modelData.h
            title: modelData.title
            value: modelData.value
            unit: modelData.unit
            toneColor: modelData.tone
            panelColor: root.theme.themeSurface
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }

    IndustrialComponents.IndustrialRegionPanel {
        x: 36
        y: 286
        width: 1454
        height: 522
        title: "P0 Conveying Replica Region"
        subtitle: "Source bunker / belt mainline / crusher / transfer chute / silo dispatch"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

        Rectangle {
            width: parent.width
            height: 420
            radius: 20
            color: "#091723"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Repeater {
                model: 8

                Rectangle {
                    required property int index
                    x: 24 + index * 176
                    y: 18
                    width: 1
                    height: parent.height - 36
                    color: "#123246"
                    opacity: 0.22
                }
            }

            Repeater {
                model: 6

                Rectangle {
                    required property int index
                    x: 24
                    y: 28 + index * 58
                    width: parent.width - 48
                    height: 1
                    color: "#143549"
                    opacity: 0.18
                }
            }

            Rectangle {
                x: 20
                y: 26
                width: 298
                height: 320
                radius: 16
                color: "#0c1d2b"
                border.width: 1
                border.color: "#1c415d"
            }

            Rectangle {
                x: 334
                y: 26
                width: 466
                height: 320
                radius: 16
                color: "#0d1c29"
                border.width: 1
                border.color: "#204666"
            }

            Rectangle {
                x: 818
                y: 26
                width: 594
                height: 320
                radius: 16
                color: "#0b1b28"
                border.width: 1
                border.color: "#214767"
            }

            Rectangle {
                x: 20
                y: 356
                width: parent.width - 40
                height: 44
                radius: 12
                color: "#08131d"
                border.width: 1
                border.color: root.theme.themeSoftLine
            }

            Repeater {
                model: root.processSectionMarkers

                delegate: Column {
                    id: sectionMarker
                    required property var modelData
                    x: modelData.x
                    y: 32
                    spacing: 4

                    Rectangle {
                        width: 172
                        height: 4
                        radius: 2
                        color: root.theme.themeAccent
                        opacity: 0.72
                    }

                    Text { text: sectionMarker.modelData.label; color: root.theme.themeText; font.pixelSize: 14; font.bold: true }
                }
            }

            Text { x: 34; y: 62; text: "Raw coal bunker and mainline infeed"; color: root.theme.themeMuted; font.pixelSize: 11 }
            Text { x: 350; y: 62; text: "Primary crusher, drive train, and route dispatch"; color: root.theme.themeMuted; font.pixelSize: 11 }
            Text { x: 834; y: 62; text: "Split chute, storage silos, route indicators, and reclaim notes"; color: root.theme.themeMuted; font.pixelSize: 11 }

            Rectangle { x: 326; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }
            Rectangle { x: 810; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }

            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(192, 192); toPoint: Qt.point(356, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(534, 192); toPoint: Qt.point(704, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(876, 192); toPoint: Qt.point(998, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(1108, 192); toPoint: Qt.point(1244, 136); lineColor: root.theme.themeWarning; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(1108, 208); toPoint: Qt.point(1244, 286); lineColor: root.theme.themeSuccess; thickness: 6 }

            IndustrialComponents.IndustrialSiloUnit {
                x: 48
                y: 104
                title: "Raw Coal Bin"
                valueText: "72%"
                levelRatio: 0.72
                state: "normal"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialConveyorSegment {
                x: 204
                y: 156
                width: 162
                height: 72
                title: "CV-01"
                statusText: "1.28 kt/h"
                state: "normal"
                iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
                panelColor: "#102437"
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialEquipmentBlock {
                x: 390
                y: 130
                width: 144
                height: 126
                title: "Crusher"
                subtitle: "Primary reduction"
                state: "normal"
                iconSource: "qrc:/runtime/assets/icons/crusher-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialConveyorSegment {
                x: 544
                y: 156
                width: 162
                height: 72
                title: "CV-02"
                statusText: "4.8 m/s"
                state: "normal"
                iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
                panelColor: "#102437"
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialEquipmentBlock {
                x: 714
                y: 132
                width: 152
                height: 122
                title: "Feeder"
                subtitle: "Dispatch gate"
                state: "stopped"
                iconSource: "qrc:/runtime/assets/icons/feeder-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            Rectangle {
                x: 984
                y: 116
                width: 128
                height: 140
                radius: 18
                color: "#0e1f2d"
                border.width: 1
                border.color: root.theme.themeAccent

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 14
                    width: 102
                    height: 74
                    source: "qrc:/runtime/assets/icons/chute-realistic.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 30
                    text: "Transfer"
                    color: root.theme.themeText
                    font.pixelSize: 15
                    font.bold: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    text: "A/B split"
                    color: root.theme.themeMuted
                    font.pixelSize: 11
                }
            }

            IndustrialComponents.IndustrialSiloUnit {
                x: 1244
                y: 44
                title: "Silo A"
                valueText: "64%"
                levelRatio: 0.64
                state: "normal"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialSiloUnit {
                x: 1244
                y: 220
                title: "Silo B"
                valueText: "48%"
                levelRatio: 0.48
                state: "stopped"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            IndustrialComponents.IndustrialStatusLight { x: 268; y: 118; label: "CV-01"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 606; y: 118; label: "CV-02"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 916; y: 116; label: "Crusher"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 916; y: 246; label: "Feeder"; state: "stopped"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 1146; y: 132; label: "Route A"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 1146; y: 282; label: "Route B"; state: "stopped"; showLabel: true; textColor: root.theme.themeText }

            Rectangle {
                x: 172
                y: 170
                width: 680
                height: 46
                radius: 10
                color: "#06111a"
                border.width: 1
                border.color: "#173c58"
                opacity: 0.84
            }

            Repeater {
                model: [
                    { x: 186, label: "MAINLINE INFEED", value: "CV-01" },
                    { x: 402, label: "PRIMARY REDUCTION", value: "CRUSHER" },
                    { x: 570, label: "DISPATCH SPEED", value: "4.8 m/s" },
                    { x: 742, label: "FEED GATE", value: "ROUTE A/B" }
                ]

                delegate: Column {
                    id: processMetricTag
                    required property var modelData
                    x: modelData.x
                    y: 178
                    spacing: 1

                    Text { text: processMetricTag.modelData.label; color: "#6fa6c7"; font.pixelSize: 9; font.bold: true }
                    Text { text: processMetricTag.modelData.value; color: root.theme.themeText; font.pixelSize: 12; font.bold: true }
                }
            }

            Rectangle {
                x: 880
                y: 286
                width: 310
                height: 62
                radius: 12
                color: "#0f2030"
                border.width: 1
                border.color: root.theme.themeAccent

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "ROUTE LOGIC"; color: root.theme.themeText; font.pixelSize: 13; font.bold: true }
                    Text { text: "Transfer chute dispatches to Silo A on load balance; Route B remains maintenance standby."; color: root.theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Rectangle {
                x: 1206
                y: 286
                width: 192
                height: 62
                radius: 12
                color: "#0b1c29"
                border.width: 1
                border.color: root.theme.themeSoftLine

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "STORAGE STATUS"; color: root.theme.themeText; font.pixelSize: 12; font.bold: true }
                    Text { text: "Silo A reclaim ready / Silo B standby"; color: root.theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Repeater {
                model: [
                    { x: 48, text: "Infeed bunker" },
                    { x: 214, text: "Primary belt" },
                    { x: 404, text: "Primary crusher" },
                    { x: 556, text: "Mainline belt" },
                    { x: 730, text: "Feed gate" },
                    { x: 996, text: "Transfer chute" },
                    { x: 1252, text: "Storage silos" }
                ]

                delegate: Text {
                    required property var modelData
                    x: modelData.x
                    y: 372
                    text: modelData.text
                    color: root.theme.themeMuted
                    font.pixelSize: 11
                    font.bold: true
                }
            }
        }
    }

    IndustrialComponents.IndustrialPanelSurface {
        x: 1520
        y: 134
        width: 642
        height: 674
        title: "Dispatch And Route Health"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText

        Repeater {
            model: root.summaryCards

            delegate: IndustrialComponents.IndustrialStatusCard {
                required property var modelData
                width: parent.width
                height: 92
                title: modelData.title
                value: modelData.value
                toneColor: modelData.tone
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeSoftLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }
        }

        IndustrialComponents.IndustrialEventList {
            width: parent.width
            height: 240
            title: "Alarm / Event List"
            events: root.alarmEvents
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
        }
    }

    IndustrialComponents.IndustrialSummaryStrip {
        x: 36
        y: 838
        width: 2126
        height: 208
        items: root.summaryStripItems
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
