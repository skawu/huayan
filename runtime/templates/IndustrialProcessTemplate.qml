pragma ComponentBehavior: Bound

import QtQuick
import "../components" as Industrial

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Route", value: "A/B", tone: theme.themeAccent },
        { title: "Flow", value: "Live", tone: theme.themeSuccess },
        { title: "Alarms", value: "01", tone: theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 228, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: theme.themeAccent },
        { x: 280, y: 134, w: 228, h: 126, title: "Storage", value: "86.4", unit: "%", tone: theme.themeSuccess },
        { x: 524, y: 134, w: 228, h: 126, title: "Energy", value: "5.8", unit: "MW", tone: theme.themeWarning },
        { x: 768, y: 134, w: 228, h: 126, title: "Dispatch", value: "04", unit: "lines", tone: theme.themeAccent }
    ]
    readonly property var summaryCards: [
        { title: "Unit Cluster", value: "12 online", tone: theme.themeSuccess },
        { title: "Safety Chain", value: "Ready", tone: theme.themeAccent },
        { title: "Maintenance", value: "1 pending", tone: theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:26  Conveyor 03 speed deviation", tone: theme.themeWarning },
        { line: "18:28  Storage level trend stable", tone: theme.themeAccent },
        { line: "18:31  Utility line inspection pending", tone: theme.themeDanger },
        { line: "18:33  Dispatch route confirmed", tone: theme.themeSuccess }
    ]
    readonly property var summaryStripItems: [
        { title: "Operations Log", tone: theme.themeAccent, description: "Flow-oriented layout keeps dashboard blocks but gives the center to process glyphs." },
        { title: "Dispatch Notes", tone: theme.themeSuccess, description: "This template demonstrates conveyors, feeder blocks, silos, connectors, and state points." },
        { title: "Alarm Summary", tone: theme.themeWarning, description: "Route splits and equipment conditions can coexist with right-side summaries." },
        { title: "Production Snapshot", tone: theme.themeAccent, description: "Template is designed to scale toward industrial process monitoring pages." }
    ]

    anchors.fill: parent

    Industrial.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "PROCESS FLOW MONITOR"
        subtitle: "Conveying chain / crusher / feeder / silo routing"
        statusItems: root.headerStatuses
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccent
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted
        statusPanelColor: theme.themeSurfaceAlt
        statusLineColor: theme.themeSoftLine
    }

    Repeater {
        model: root.metricCards

        delegate: Industrial.IndustrialMetricCard {
            required property var modelData
            x: modelData.x
            y: modelData.y
            width: modelData.w
            height: modelData.h
            title: modelData.title
            value: modelData.value
            unit: modelData.unit
            toneColor: modelData.tone
            panelColor: theme.themeSurface
            lineColor: theme.themeLine
            textColor: theme.themeText
            mutedTextColor: theme.themeMuted
        }
    }

    Industrial.IndustrialRegionPanel {
        x: 36
        y: 286
        width: 1388
        height: 522
        title: "Process Main Region"
        subtitle: "Conveying / silo / crushing / discharge flow prototype"
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccentSoft
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted

        Rectangle {
            width: parent.width
            height: 420
            radius: 18
            color: "#0a1824"
            border.width: 1
            border.color: theme.themeSoftLine

            Industrial.IndustrialFlowConnector { fromPoint: Qt.point(168, 194); toPoint: Qt.point(360, 194); lineColor: theme.themeAccent; thickness: 6 }
            Industrial.IndustrialFlowConnector { fromPoint: Qt.point(520, 194); toPoint: Qt.point(700, 194); lineColor: theme.themeAccent; thickness: 6 }
            Industrial.IndustrialFlowConnector { fromPoint: Qt.point(820, 194); toPoint: Qt.point(1012, 194); lineColor: theme.themeAccent; thickness: 6 }
            Industrial.IndustrialFlowConnector { fromPoint: Qt.point(1120, 194); toPoint: Qt.point(1244, 140); lineColor: theme.themeWarning; thickness: 6 }
            Industrial.IndustrialFlowConnector { fromPoint: Qt.point(1120, 210); toPoint: Qt.point(1244, 280); lineColor: theme.themeSuccess; thickness: 6 }

            Industrial.IndustrialSiloUnit {
                x: 34; y: 76; title: "Raw Coal Bin"; valueText: "72%"; levelRatio: 0.72; state: "normal"
                panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialConveyorSegment {
                x: 188; y: 156; width: 172; height: 68; title: "CV-01"; statusText: "1.28 kt/h"; state: "normal"
                panelColor: "#102437"; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialEquipmentBlock {
                x: 364; y: 138; width: 156; height: 112; title: "Crusher"; subtitle: "Primary unit"; state: "normal"
                panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialConveyorSegment {
                x: 528; y: 156; width: 172; height: 68; title: "CV-02"; statusText: "Route A"; state: "normal"
                panelColor: "#102437"; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialEquipmentBlock {
                x: 708; y: 138; width: 112; height: 112; title: "Feeder"; subtitle: "Split node"; state: "stopped"
                panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialSiloUnit {
                x: 1238; y: 36; title: "Silo A"; valueText: "64%"; levelRatio: 0.64; state: "normal"
                panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialSiloUnit {
                x: 1238; y: 214; title: "Silo B"; valueText: "48%"; levelRatio: 0.48; state: "stopped"
                panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
            }
            Industrial.IndustrialStatusLight { x: 276; y: 118; label: "CV-01"; state: "normal"; showLabel: true; textColor: theme.themeText }
            Industrial.IndustrialStatusLight { x: 614; y: 118; label: "CV-02"; state: "normal"; showLabel: true; textColor: theme.themeText }
            Industrial.IndustrialStatusLight { x: 884; y: 156; label: "Route A"; state: "normal"; showLabel: true; textColor: theme.themeText }
            Industrial.IndustrialStatusLight { x: 884; y: 246; label: "Route B"; state: "stopped"; showLabel: true; textColor: theme.themeText }

            Text { x: 880; y: 112; text: "Process Route Split"; color: theme.themeText; font.pixelSize: 18; font.bold: true }
            Text { x: 880; y: 136; text: "Conveying chain / crusher / silo routing"; color: theme.themeMuted; font.pixelSize: 12 }

            Rectangle {
                x: 874; y: 318; width: 310; height: 74; radius: 14
                color: "#0f2030"; border.width: 1; border.color: theme.themeAccent
                Column {
                    anchors.fill: parent; anchors.margins: 12; spacing: 4
                    Text { text: "Process Route Note"; color: theme.themeText; font.pixelSize: 15; font.bold: true }
                    Text { text: "This template prioritizes glyph chains, state points, and routing logic over area cards."; color: theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 11 }
                }
            }
        }
    }

    Rectangle {
        x: 1454
        y: 134
        width: 708
        height: 674
        radius: 22
        color: theme.themeSurface
        border.width: 1
        border.color: theme.themeLine

        Column {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 12

            Text { text: "Status Summary"; color: theme.themeText; font.pixelSize: 20; font.bold: true }

            Repeater {
                model: root.summaryCards

                delegate: Industrial.IndustrialStatusCard {
                    required property var modelData
                    width: parent.width
                    height: 92
                    title: modelData.title
                    value: modelData.value
                    toneColor: modelData.tone
                    panelColor: theme.themeSurfaceAlt
                    lineColor: theme.themeSoftLine
                    textColor: theme.themeText
                    mutedTextColor: theme.themeMuted
                }
            }

            Industrial.IndustrialEventList {
                width: parent.width
                height: 240
                title: "Alarm / Event List"
                events: root.alarmEvents
                panelColor: theme.themeSurfaceDeep
                lineColor: theme.themeSoftLine
                rowColor: "#0b1722"
                textColor: theme.themeText
            }
        }
    }

    Industrial.IndustrialSummaryStrip {
        x: 36
        y: 838
        width: 2126
        height: 208
        items: root.summaryStripItems
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        blockColor: theme.themeSurfaceAlt
        blockLineColor: theme.themeSoftLine
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted
    }
}
