pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Mode", value: "Dispatch Auto", tone: root.theme.themeAccent },
        { title: "Plant", value: "Stable", tone: root.theme.themeSuccess },
        { title: "Alarm", value: "03 Active", tone: root.theme.themeWarning }
    ]

    readonly property var metricCards: [
        { x: 34, y: 132, w: 244, h: 116, title: "Throughput", value: "12.8", unit: "kt / h", tone: root.theme.themeAccent },
        { x: 294, y: 132, w: 244, h: 116, title: "Line Load", value: "84", unit: "%", tone: root.theme.themeSuccess },
        { x: 554, y: 132, w: 244, h: 116, title: "Storage", value: "72", unit: "%", tone: root.theme.themeWarning },
        { x: 814, y: 132, w: 244, h: 116, title: "Dispatch", value: "04", unit: "routes", tone: root.theme.themeAccent }
    ]

    readonly property var sideStatusItems: [
        { title: "Mainline Cluster", value: "8 / 9 Online", note: "Conveying stable", tone: root.theme.themeSuccess, iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg" },
        { title: "Storage Zone", value: "2 Bin Ready", note: "Dispatch enabled", tone: root.theme.themeAccent, iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg" },
        { title: "Safety Monitor", value: "3 Alert", note: "Inspection pending", tone: root.theme.themeWarning, iconSource: "qrc:/runtime/assets/icons/warning-triangle.svg" }
    ]

    readonly property var alarmRows: [
        { time: "09:12", tag: "CV-03", message: "Speed deviation recovered", state: "normal" },
        { time: "09:16", tag: "ST-02", message: "High level warning latched", state: "alarm" },
        { time: "09:18", tag: "YARD", message: "Loader route switched to line B", state: "normal" },
        { time: "09:21", tag: "UTIL", message: "Power feeder inspection pending", state: "alarm" }
    ]

    readonly property var bottomSummaryItems: [
        { title: "Production Dispatch", tone: root.theme.themeAccent, description: "Shift target on track. Mainline conveying and storage routing remain in automatic dispatch mode." },
        { title: "Storage Summary", tone: root.theme.themeSuccess, description: "Dual storage bins remain available for reclaim and outbound loading. Utilization remains within expected range." },
        { title: "Alarm Focus", tone: root.theme.themeWarning, description: "Current alerts are concentrated in storage instrumentation and utility inspection, not in the mainline chain." },
        { title: "Operator Notes", tone: root.theme.themeAccent, description: "This overview page reserves the center for whole-plant posture and keeps detailed process monitoring on the frozen first P0 page." }
    ]

    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#07111a" }
            GradientStop { position: 0.55; color: "#08141d" }
            GradientStop { position: 1.0; color: "#061019" }
        }
    }

    IndustrialComponents.IndustrialOverviewHeaderSection {
        x: 34
        y: 24
        width: 2132
        height: 86
        theme: root.theme
        title: "P0 CENTRAL CONTROL OVERVIEW"
        subtitle: "Plant-wide dispatch posture / conveying summary / storage readiness / safety and alarm overview"
        statusItems: root.headerStatuses
    }

    IndustrialComponents.IndustrialOverviewKpiBand {
        x: 34
        y: 132
        width: 1024
        height: 116
        theme: root.theme
        cards: root.metricCards
    }

    IndustrialComponents.IndustrialOverviewMainRegion {
        x: 34
        y: 272
        width: 1510
        height: 542
        theme: root.theme
        overviewCards: [
            { x: 76, y: 274, w: 258, h: 92, title: "Route A", value: "Dispatch online", tone: root.theme.themeAccent },
            { x: 360, y: 274, w: 258, h: 92, title: "Route B", value: "Storage ready", tone: root.theme.themeSuccess },
            { x: 644, y: 274, w: 258, h: 92, title: "Loading Posture", value: "2 bays armed", tone: root.theme.themeWarning },
            { x: 1032, y: 274, w: 210, h: 92, title: "Utility Rail", value: "Power 98%", tone: root.theme.themeAccent },
            { x: 1260, y: 274, w: 210, h: 92, title: "Alarm Focus", value: "Storage / Utility", tone: root.theme.themeWarning }
        ]
    }

    IndustrialComponents.IndustrialOverviewSummaryRail {
        x: 1570
        y: 132
        width: 594
        height: 682
        theme: root.theme
        sideStatusItems: root.sideStatusItems
        alarmRows: root.alarmRows
    }

    IndustrialComponents.IndustrialOverviewBottomSummary {
        x: 34
        y: 842
        width: 2130
        height: 198
        theme: root.theme
        summaryItems: root.bottomSummaryItems
    }
}
