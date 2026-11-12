pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/video" as VideoComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Video", value: "04 online", tone: root.theme.themeAccent },
        { title: "Events", value: "Live", tone: root.theme.themeSuccess },
        { title: "Alerts", value: "03", tone: root.theme.themeWarning }
    ]
    readonly property var videoTiles: [
        { title: "Transfer Corridor", statusText: "Online", footerText: "Cam-01  Main corridor / belt feed", state: "online" },
        { title: "Crusher Chamber", statusText: "Online", footerText: "Cam-02  Crusher and feeder inlet", state: "online" },
        { title: "Silo Loading", statusText: "Alarm", footerText: "Cam-03  Material drop and dust zone", state: "alarm" },
        { title: "Dispatch Exit", statusText: "Offline", footerText: "Cam-04  Vehicle transfer gate", state: "offline" }
    ]
    readonly property var sideSummaryItems: [
        { title: "Valve Train", value: "Normal", note: "2 routes open", tone: root.theme.themeSuccess, iconSource: "qrc:/assets/primitives/devices/fluid/device-valve-gate.svg" },
        { title: "Pump Group", value: "5/6", note: "1 standby", tone: root.theme.themeAccent, iconSource: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg" },
        { title: "Ventilation", value: "Stable", note: "Fan group nominal", tone: root.theme.themeWarning, iconSource: "qrc:/assets/primitives/devices/drive/device-fan.svg" }
    ]
    readonly property var alarmRows: [
        { time: "18:21", tag: "Cam-03", message: "Loading point obstruction suspected", state: "alarm" },
        { time: "18:24", tag: "Fan-02", message: "Airflow below monitoring threshold", state: "alarm" },
        { time: "18:26", tag: "Pump-01", message: "Pressure loop stable", state: "normal" },
        { time: "18:28", tag: "Gate-A", message: "Dispatch lane clear", state: "normal" }
    ]
    readonly property var trendPanels: [
        { title: "Alarm Frequency", value: "03", label: "last 10 min", accent: root.theme.themeWarning },
        { title: "Line Throughput", value: "1.24", label: "kt/h", accent: root.theme.themeAccent }
    ]

    anchors.fill: parent

    CommonComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "JOINT VIDEO MONITOR"
        subtitle: "Video wall / alarm feed / process status / trend summary"
        statusItems: root.headerStatuses
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccent
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
        statusPanelColor: root.theme.themeSurfaceAlt
        statusLineColor: root.theme.themeSoftLine
    }

    CommonComponents.IndustrialPanelSurface {
        x: 36
        y: 134
        width: 1368
        height: 680
        title: "Video Wall"
        subtitle: "Process observation / alarm verification / remote watch"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        Grid {
            columns: 2
            rowSpacing: 16
            columnSpacing: 16

            Repeater {
                model: root.videoTiles

                delegate: VideoComponents.HyIndustrialVideoTile {
                    required property var modelData
                    width: 658
                    height: 246
                    title: modelData.title
                    statusText: modelData.statusText
                    footerText: modelData.footerText
                    state: modelData.state
                    panelColor: root.theme.themeSurfaceAlt
                    lineColor: root.theme.themeLine
                    textColor: root.theme.themeText
                    mutedTextColor: root.theme.themeMuted
                }
            }
        }
    }

    CommonComponents.IndustrialPanelSurface {
        x: 1428
        y: 134
        width: 734
        height: 680
        title: "Joint Monitor Summary"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText

        CommonComponents.HyIndustrialSideStatusPanel {
            width: parent.width
            height: 266
            title: "Side Status"
            items: root.sideSummaryItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        Row {
            spacing: 12

            Repeater {
                model: root.trendPanels

                delegate: CommonComponents.HyIndustrialTrendPanel {
                    required property var modelData
                    width: 343
                    height: 148
                    title: modelData.title
                    summaryValue: modelData.value
                    summaryLabel: modelData.label
                    panelColor: root.theme.themeSurfaceAlt
                    lineColor: root.theme.themeSoftLine
                    accentColor: modelData.accent
                    textColor: root.theme.themeText
                    mutedTextColor: root.theme.themeMuted
                }
            }
        }

        CommonComponents.IndustrialAlarmTable {
            width: parent.width
            height: 212
            title: "Alarm / Event Table"
            rows: root.alarmRows
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }

    CommonComponents.IndustrialSummaryStrip {
        x: 36
        y: 838
        width: 2126
        height: 208
        items: [
            { title: "Video Notes", tone: root.theme.themeAccent, description: "Video pages combine monitoring tiles, summary zones, and event tables in one template." },
            { title: "Alarm Focus", tone: root.theme.themeWarning, description: "Heavy-content layout targets surveillance, operator watch, and alarm verification workflows." },
            { title: "Trend Snapshot", tone: root.theme.themeSuccess, description: "Trend panels remain lightweight but distinct from plain cards or empty placeholders." },
            { title: "Asset Usage", tone: root.theme.themeAccent, description: "SVG icons now support video, warning, trend, pump, fan, and valve visual language." }
        ]
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
