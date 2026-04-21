pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents
import "../qml/components/overview" as OverviewComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Mode", value: "Dispatch Auto", tone: root.theme.themeAccent },
        { title: "Plant", value: "Stable", tone: root.theme.themeSuccess },
        { title: "Alarm", value: "03 Active", tone: root.theme.themeWarning }
    ]

    readonly property var metricCards: [
        { x: 34, y: 132, w: 250, h: 116, title: "Throughput", value: "12.8", unit: "kt / h", tone: root.theme.themeAccent },
        { x: 300, y: 132, w: 250, h: 116, title: "Line Load", value: "84", unit: "%", tone: root.theme.themeSuccess },
        { x: 566, y: 132, w: 250, h: 116, title: "Storage", value: "72", unit: "%", tone: root.theme.themeWarning },
        { x: 832, y: 132, w: 250, h: 116, title: "Dispatch", value: "04", unit: "routes", tone: root.theme.themeAccent }
    ]

    readonly property var sideStatusItems: [
        { title: "Mainline Cluster", value: "8 / 9 Online", note: "Conveying stable", tone: root.theme.themeSuccess, iconSource: "../assets/icons/belt-conveyor-realistic.svg" },
        { title: "Storage Zone", value: "2 Bin Ready", note: "Dispatch enabled", tone: root.theme.themeAccent, iconSource: "../assets/icons/silo-realistic.svg" },
        { title: "Safety Monitor", value: "3 Alert", note: "Inspection pending", tone: root.theme.themeWarning, iconSource: "../assets/icons/monitoring/warning-triangle.svg" }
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
        sectionTag: "P0 OVERVIEW"
        title: "P0 CENTRAL CONTROL OVERVIEW"
        subtitle: "Plant-wide dispatch posture / conveying summary / storage readiness / safety and alarm overview"
        statusItems: root.headerStatuses
    }

    IndustrialComponents.IndustrialOverviewKpiBand {
        x: 34
        y: 132
        width: 1062
        height: 156
        theme: root.theme
        cards: root.metricCards
    }

    IndustrialComponents.IndustrialOverviewMainRegion {
        x: 34
        y: 300
        width: 1650
        height: 590
        theme: root.theme
        overviewCards: [
            { x: 84, y: 444, w: 300, h: 84, title: "Route A", value: "Dispatch online", note: "Outbound bay 01 ready for loading", tone: root.theme.themeAccent },
            { x: 402, y: 444, w: 300, h: 84, title: "Route B", value: "Storage ready", note: "Reclaim route aligned to storage bin", tone: root.theme.themeSuccess },
            { x: 720, y: 444, w: 324, h: 84, title: "Loading Posture", value: "2 bays armed", note: "Truck and rail dispatch windows stay open", tone: root.theme.themeWarning },
            { x: 1172, y: 444, w: 224, h: 84, title: "Utility Rail", value: "Power 98%", note: "Auxiliary power stable", tone: root.theme.themeAccent },
            { x: 1412, y: 444, w: 224, h: 84, title: "Alarm Focus", value: "Storage / Utility", note: "Two areas require operator attention", tone: root.theme.themeWarning }
        ]
    }

    OverviewComponents.IndustrialOverviewSummaryRail {
        x: 1702
        y: 132
        width: 462
        height: 746
        theme: root.theme
        sideStatusItems: root.sideStatusItems
        alarmRows: root.alarmRows
    }

    OverviewComponents.IndustrialOverviewBottomSummary {
        x: 34
        y: 888
        width: 2130
        height: 158
        theme: root.theme
        summaryItems: root.bottomSummaryItems
    }
}
