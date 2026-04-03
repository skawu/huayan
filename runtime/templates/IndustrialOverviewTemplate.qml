pragma ComponentBehavior: Bound

import QtQuick
import "../components" as Industrial

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Mode", value: "Auto", tone: theme.themeAccent },
        { title: "Status", value: "Stable", tone: theme.themeSuccess },
        { title: "Alarms", value: "02", tone: theme.themeWarning }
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
        { title: "Operations Log", tone: theme.themeAccent, description: "Runtime page templates now cover overview, process, and system detail layouts." },
        { title: "Dispatch Notes", tone: theme.themeSuccess, description: "This template emphasizes KPI tiles, region distribution, and site-wide summary blocks." },
        { title: "Alarm Summary", tone: theme.themeWarning, description: "Bottom strip remains reusable for list, report, and message summaries." },
        { title: "Production Snapshot", tone: theme.themeAccent, description: "Overview pages can reserve the center for area snapshots and quick health states." }
    ]

    anchors.fill: parent

    Industrial.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "CENTRAL CONTROL OVERVIEW"
        subtitle: "Conveying / storage / safety / utility overview"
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
        title: "Overview Main Region"
        subtitle: "Area distribution / process snapshots / reserved overview graphics"
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccentSoft
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted

        Row {
            width: parent.width
            height: 420
            spacing: 18

            Repeater {
                model: [
                    { title: "Raw Coal Area", value: "Stable", tone: theme.themeSuccess },
                    { title: "Transfer Zone", value: "2 alerts", tone: theme.themeWarning },
                    { title: "Dispatch Region", value: "Auto", tone: theme.themeAccent }
                ]

                delegate: Rectangle {
                    required property var modelData
                    width: 430
                    height: 420
                    radius: 18
                    color: theme.themeSurfaceAlt
                    border.width: 1
                    border.color: theme.themeSoftLine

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
                                color: modelData.tone
                            }

                            Column {
                                spacing: 3

                                Text { text: modelData.title; color: theme.themeText; font.pixelSize: 18; font.bold: true }
                                Text { text: modelData.value; color: modelData.tone; font.pixelSize: 12; font.bold: true }
                            }

                            Item { width: 1; height: 1 }

                            Image {
                                width: 30
                                height: 30
                                source: index === 1 ? "qrc:/runtime/assets/icons/camera.svg" : "qrc:/runtime/assets/icons/gauge.svg"
                                fillMode: Image.PreserveAspectFit
                                opacity: 0.88
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: theme.themeSoftLine
                        }

                        Repeater {
                            model: 3

                            delegate: Rectangle {
                                required property int index
                                width: parent.width
                                height: 102
                                radius: 14
                                color: "#0b1722"
                                border.width: 1
                                border.color: index === 1 ? theme.themeAccent : theme.themeSoftLine

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 6

                                    Text { text: "Area Snapshot " + (index + 1); color: theme.themeMuted; font.pixelSize: 11 }
                                    Text { text: index === 1 ? "Conveying chain healthy" : "Reserved for regional symbols"; color: theme.themeText; font.pixelSize: 16; font.bold: true }
                                    Rectangle { width: 96; height: 3; radius: 2; color: index === 1 ? theme.themeAccent : modelData.tone }
                                }
                            }
                        }
                    }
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
