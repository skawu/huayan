pragma ComponentBehavior: Bound

import QtQuick
import "../components" as Industrial

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Video", value: "04 online", tone: theme.themeAccent },
        { title: "Events", value: "Live", tone: theme.themeSuccess },
        { title: "Alerts", value: "03", tone: theme.themeWarning }
    ]
    readonly property var videoTiles: [
        { title: "Transfer Corridor", statusText: "Online", footerText: "Cam-01  Main corridor / belt feed", state: "online" },
        { title: "Crusher Chamber", statusText: "Online", footerText: "Cam-02  Crusher and feeder inlet", state: "online" },
        { title: "Silo Loading", statusText: "Alarm", footerText: "Cam-03  Material drop and dust zone", state: "alarm" },
        { title: "Dispatch Exit", statusText: "Offline", footerText: "Cam-04  Vehicle transfer gate", state: "offline" }
    ]
    readonly property var sideSummaryItems: [
        { title: "Valve Train", value: "Normal", note: "2 routes open", tone: theme.themeSuccess, iconSource: "qrc:/runtime/assets/icons/valve.svg" },
        { title: "Pump Group", value: "5/6", note: "1 standby", tone: theme.themeAccent, iconSource: "qrc:/runtime/assets/icons/pump.svg" },
        { title: "Ventilation", value: "Stable", note: "Fan group nominal", tone: theme.themeWarning, iconSource: "qrc:/runtime/assets/icons/fan.svg" }
    ]
    readonly property var alarmRows: [
        { time: "18:21", tag: "Cam-03", message: "Loading point obstruction suspected", state: "alarm" },
        { time: "18:24", tag: "Fan-02", message: "Airflow below monitoring threshold", state: "alarm" },
        { time: "18:26", tag: "Pump-01", message: "Pressure loop stable", state: "normal" },
        { time: "18:28", tag: "Gate-A", message: "Dispatch lane clear", state: "normal" }
    ]
    readonly property var trendPanels: [
        { title: "Alarm Frequency", value: "03", label: "last 10 min", accent: theme.themeWarning },
        { title: "Line Throughput", value: "1.24", label: "kt/h", accent: theme.themeAccent }
    ]

    anchors.fill: parent

    Industrial.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "JOINT VIDEO MONITOR"
        subtitle: "Video wall / alarm feed / process status / trend summary"
        statusItems: root.headerStatuses
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccent
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted
        statusPanelColor: theme.themeSurfaceAlt
        statusLineColor: theme.themeSoftLine
    }

    Rectangle {
        x: 36
        y: 134
        width: 1368
        height: 680
        radius: 22
        color: theme.themeSurfaceDeep
        border.width: 1
        border.color: theme.themeLine

        Column {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 14

            Row {
                spacing: 12

                Text {
                    text: "Video Wall"
                    color: theme.themeText
                    font.pixelSize: 20
                    font.bold: true
                }

                Image {
                    width: 120
                    height: 12
                    source: "qrc:/runtime/assets/icons/panel-divider.svg"
                    fillMode: Image.PreserveAspectFit
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: 0.9
                }

                Text {
                    text: "Process observation / alarm verification / remote watch"
                    color: theme.themeMuted
                    font.pixelSize: 12
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Grid {
                columns: 2
                rowSpacing: 16
                columnSpacing: 16

                Repeater {
                    model: root.videoTiles

                    delegate: Industrial.IndustrialVideoTile {
                        required property var modelData
                        width: 658
                        height: 246
                        title: modelData.title
                        statusText: modelData.statusText
                        footerText: modelData.footerText
                        state: modelData.state
                        panelColor: theme.themeSurfaceAlt
                        lineColor: theme.themeLine
                        textColor: theme.themeText
                        mutedTextColor: theme.themeMuted
                    }
                }
            }
        }
    }

    Rectangle {
        x: 1428
        y: 134
        width: 734
        height: 680
        radius: 22
        color: theme.themeSurface
        border.width: 1
        border.color: theme.themeLine

        Column {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 14

            Industrial.IndustrialSideStatusPanel {
                width: parent.width
                height: 266
                title: "Side Status"
                items: root.sideSummaryItems
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeSoftLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            Row {
                spacing: 12

                Repeater {
                    model: root.trendPanels

                    delegate: Industrial.IndustrialTrendPanel {
                        required property var modelData
                        width: 343
                        height: 148
                        title: modelData.title
                        summaryValue: modelData.value
                        summaryLabel: modelData.label
                        panelColor: theme.themeSurfaceAlt
                        lineColor: theme.themeSoftLine
                        accentColor: modelData.accent
                        textColor: theme.themeText
                        mutedTextColor: theme.themeMuted
                    }
                }
            }

            Industrial.IndustrialAlarmTable {
                width: parent.width
                height: 212
                title: "Alarm / Event Table"
                rows: root.alarmRows
                panelColor: theme.themeSurfaceDeep
                lineColor: theme.themeSoftLine
                rowColor: "#0b1722"
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }
        }
    }

    Industrial.IndustrialSummaryStrip {
        x: 36
        y: 838
        width: 2126
        height: 208
        items: [
            { title: "Video Notes", tone: theme.themeAccent, description: "Video pages combine monitoring tiles, summary zones, and event tables in one template." },
            { title: "Alarm Focus", tone: theme.themeWarning, description: "Heavy-content layout targets surveillance, operator watch, and alarm verification workflows." },
            { title: "Trend Snapshot", tone: theme.themeSuccess, description: "Trend panels remain lightweight but distinct from plain cards or empty placeholders." },
            { title: "Asset Usage", tone: theme.themeAccent, description: "SVG icons now support video, warning, trend, pump, fan, and valve visual language." }
        ]
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        blockColor: theme.themeSurfaceAlt
        blockLineColor: theme.themeSoftLine
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted
    }
}
