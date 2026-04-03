pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Route", value: "A/B", tone: root.theme.themeAccent },
        { title: "Flow", value: "Live", tone: root.theme.themeSuccess },
        { title: "Alarms", value: "01", tone: root.theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 228, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: root.theme.themeAccent },
        { x: 280, y: 134, w: 228, h: 126, title: "Storage", value: "86.4", unit: "%", tone: root.theme.themeSuccess },
        { x: 524, y: 134, w: 228, h: 126, title: "Energy", value: "5.8", unit: "MW", tone: root.theme.themeWarning },
        { x: 768, y: 134, w: 228, h: 126, title: "Dispatch", value: "04", unit: "lines", tone: root.theme.themeAccent }
    ]
    readonly property var summaryCards: [
        { title: "Unit Cluster", value: "12 online", tone: root.theme.themeSuccess },
        { title: "Safety Chain", value: "Ready", tone: root.theme.themeAccent },
        { title: "Maintenance", value: "1 pending", tone: root.theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:26  Conveyor 03 speed deviation", tone: root.theme.themeWarning },
        { line: "18:28  Storage level trend stable", tone: root.theme.themeAccent },
        { line: "18:31  Utility line inspection pending", tone: root.theme.themeDanger },
        { line: "18:33  Dispatch route confirmed", tone: root.theme.themeSuccess }
    ]
    readonly property var summaryStripItems: [
        { title: "Operations Log", tone: root.theme.themeAccent, description: "Flow-oriented layout keeps dashboard blocks but gives the center to process glyphs." },
        { title: "Dispatch Notes", tone: root.theme.themeSuccess, description: "This template demonstrates conveyors, feeder blocks, silos, connectors, and state points." },
        { title: "Alarm Summary", tone: root.theme.themeWarning, description: "Route splits and equipment conditions can coexist with right-side summaries." },
        { title: "Production Snapshot", tone: root.theme.themeAccent, description: "Template is designed to scale toward industrial process monitoring pages." }
    ]

    anchors.fill: parent

    IndustrialComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "PROCESS FLOW MONITOR"
        subtitle: "Conveying chain / crusher / feeder / silo routing"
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
        width: 1388
        height: 522
        title: "Process Main Region"
        subtitle: "Conveying / silo / crushing / discharge flow prototype"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

        Rectangle {
            width: parent.width
            height: 420
            radius: 18
            color: "#0a1824"
            border.width: 1
            border.color: root.theme.themeSoftLine

            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(168, 194); toPoint: Qt.point(360, 194); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(520, 194); toPoint: Qt.point(700, 194); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(820, 194); toPoint: Qt.point(1012, 194); lineColor: root.theme.themeAccent; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(1120, 194); toPoint: Qt.point(1244, 140); lineColor: root.theme.themeWarning; thickness: 6 }
            IndustrialComponents.IndustrialFlowConnector { fromPoint: Qt.point(1120, 210); toPoint: Qt.point(1244, 280); lineColor: root.theme.themeSuccess; thickness: 6 }

            IndustrialComponents.IndustrialSiloUnit {
                x: 34; y: 76; title: "Raw Coal Bin"; valueText: "72%"; levelRatio: 0.72; state: "normal"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialConveyorSegment {
                x: 188; y: 156; width: 172; height: 68; title: "CV-01"; statusText: "1.28 kt/h"; state: "normal"
                iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
                panelColor: "#102437"; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialEquipmentBlock {
                x: 364; y: 138; width: 156; height: 112; title: "Crusher"; subtitle: "Primary unit"; state: "normal"
                iconSource: "qrc:/runtime/assets/icons/crusher-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialConveyorSegment {
                x: 528; y: 156; width: 172; height: 68; title: "CV-02"; statusText: "Route A"; state: "normal"
                iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
                panelColor: "#102437"; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialEquipmentBlock {
                x: 708; y: 138; width: 112; height: 112; title: "Feeder"; subtitle: "Split node"; state: "stopped"
                iconSource: "qrc:/runtime/assets/icons/feeder-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialSiloUnit {
                x: 1238; y: 36; title: "Silo A"; valueText: "64%"; levelRatio: 0.64; state: "normal"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialSiloUnit {
                x: 1238; y: 214; title: "Silo B"; valueText: "48%"; levelRatio: 0.48; state: "stopped"
                iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
                panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
            }
            IndustrialComponents.IndustrialStatusLight { x: 276; y: 118; label: "CV-01"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 614; y: 118; label: "CV-02"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 884; y: 156; label: "Route A"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            IndustrialComponents.IndustrialStatusLight { x: 884; y: 246; label: "Route B"; state: "stopped"; showLabel: true; textColor: root.theme.themeText }

            Text { x: 880; y: 112; text: "Process Route Split"; color: root.theme.themeText; font.pixelSize: 18; font.bold: true }
            Text { x: 880; y: 136; text: "Conveying chain / crusher / silo routing"; color: root.theme.themeMuted; font.pixelSize: 12 }

            Image {
                x: 930
                y: 202
                width: 104
                height: 68
                source: "qrc:/runtime/assets/icons/chute-realistic.svg"
                fillMode: Image.PreserveAspectFit
                opacity: 0.92
                smooth: true
            }

            Rectangle {
                x: 874; y: 318; width: 310; height: 74; radius: 14
                color: "#0f2030"; border.width: 1; border.color: root.theme.themeAccent
                Column {
                    anchors.fill: parent; anchors.margins: 12; spacing: 4
                    Text { text: "Process Route Note"; color: root.theme.themeText; font.pixelSize: 15; font.bold: true }
                    Text { text: "This template prioritizes glyph chains, state points, and routing logic over area cards."; color: root.theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 11 }
                }
            }
        }
    }

    IndustrialComponents.IndustrialPanelSurface {
        x: 1454
        y: 134
        width: 708
        height: 674
        title: "Status Summary"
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
