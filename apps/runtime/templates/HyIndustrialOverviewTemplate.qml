pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Mode", value: "Auto", tone: root.theme.themeAccent },
        { title: "Status", value: "Stable", tone: root.theme.themeSuccess },
        { title: "Alarms", value: "02", tone: root.theme.themeWarning }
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
        { title: "Operations Log", tone: root.theme.themeAccent, description: "Runtime page templates now cover overview, process, and system detail layouts." },
        { title: "Dispatch Notes", tone: root.theme.themeSuccess, description: "This template emphasizes KPI tiles, region distribution, and site-wide summary blocks." },
        { title: "Alarm Summary", tone: root.theme.themeWarning, description: "Bottom strip remains reusable for list, report, and message summaries." },
        { title: "Production Snapshot", tone: root.theme.themeAccent, description: "Overview pages can reserve the center for area snapshots and quick health states." }
    ]

    anchors.fill: parent

    CommonComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "CENTRAL CONTROL OVERVIEW"
        subtitle: "Conveying / storage / safety / utility overview"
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

        delegate: CommonComponents.IndustrialMetricCard {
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

    CommonComponents.HyIndustrialRegionPanel {
        x: 36
        y: 286
        width: 1388
        height: 522
        title: "Overview Main Region"
        subtitle: "Area distribution / process snapshots / reserved overview graphics"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

        Row {
            width: parent.width
            height: 420
            spacing: 18

            Repeater {
                model: [
                    { title: "Raw Coal Area", value: "Stable", tone: root.theme.themeSuccess },
                    { title: "Transfer Zone", value: "2 alerts", tone: root.theme.themeWarning },
                    { title: "Dispatch Region", value: "Auto", tone: root.theme.themeAccent }
                ]

                delegate: Rectangle {
                    id: overviewAreaCard
                    required property var modelData
                    required property int index
                    width: 430
                    height: 420
                    radius: 18
                    color: root.theme.themeSurfaceAlt
                    border.width: 1
                    border.color: root.theme.themeSoftLine

                    Column {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12

                        Row {
                            spacing: 10

                            Rectangle {
                                width: 8
                                height: 22
                                radius: 4
                                color: overviewAreaCard.modelData.tone
                            }

                            Column {
                                spacing: 3

                                Text { text: overviewAreaCard.modelData.title; color: root.theme.themeText; font.pixelSize: 18; font.bold: true }
                                Text { text: overviewAreaCard.modelData.value; color: overviewAreaCard.modelData.tone; font.pixelSize: 12; font.bold: true }
                            }

                            Item { width: 1; height: 1 }

                            Image {
                                width: 30
                                height: 30
                                source: overviewAreaCard.index === 1 ? "qrc:/assets/primitives/devices/material/device-camera-node.svg" : "qrc:/assets/primitives/devices/measure/device-pressure-gauge.svg"
                                fillMode: Image.PreserveAspectFit
                                opacity: 0.88
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: root.theme.themeSoftLine
                        }

                        Repeater {
                            model: 3

                            delegate: Rectangle {
                                id: areaSnapshotCard
                                required property int index
                                width: parent.width
                                height: 102
                                radius: 14
                                color: "#0b1722"
                                border.width: 1
                                border.color: areaSnapshotCard.index === 1 ? root.theme.themeAccent : root.theme.themeSoftLine

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 6

                                    Text { text: "Area Snapshot " + (areaSnapshotCard.index + 1); color: root.theme.themeMuted; font.pixelSize: 11 }
                                    Text { text: areaSnapshotCard.index === 1 ? "Conveying chain healthy" : "Reserved for regional symbols"; color: root.theme.themeText; font.pixelSize: 16; font.bold: true }
                                    Rectangle { width: 96; height: 3; radius: 2; color: areaSnapshotCard.index === 1 ? root.theme.themeAccent : overviewAreaCard.modelData.tone }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    CommonComponents.IndustrialPanelSurface {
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

            delegate: CommonComponents.IndustrialStatusCard {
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

        CommonComponents.HyIndustrialEventList {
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

    CommonComponents.IndustrialSummaryStrip {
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
