pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../templates" as RuntimeTemplates

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Line", value: "A-01", tone: root.theme.themeAccent },
        { title: "Route", value: "Silo A", tone: root.theme.themeSuccess },
        { title: "Alert", value: "01", tone: root.theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 246, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: root.theme.themeAccent },
        { x: 296, y: 134, w: 246, h: 126, title: "Crusher Load", value: "76", unit: "%", tone: root.theme.themeWarning },
        { x: 556, y: 134, w: 246, h: 126, title: "Storage Level", value: "64.2", unit: "%", tone: root.theme.themeSuccess },
        { x: 816, y: 134, w: 246, h: 126, title: "Mainline Speed", value: "4.8", unit: "m/s", tone: root.theme.themeAccent }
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
    readonly property var summaryStripItems: [
        { title: "Replica Focus", tone: root.theme.themeAccent, description: "P0 page prioritizes real device semantics, route logic, and dense industrial framing." },
        { title: "Mainline Logic", tone: root.theme.themeSuccess, description: "Raw bin -> belt -> crusher -> mainline -> chute split -> storage routing." },
        { title: "Operator Checks", tone: root.theme.themeWarning, description: "State lights, chute condition, crusher load, and route notes stay visible on one screen." },
        { title: "V1 Goal", tone: root.theme.themeAccent, description: "This page is the first path toward one-to-one replication of the owner reference screens." }
    ]

    RuntimeTemplates.HyIndustrialProcessReplicaRegion {
        x: 36
        y: 286
        width: 1476
        height: 522
        theme: root.theme
    }
    CommonComponents.IndustrialPanelSurface {
        x: 1538
        y: 134
        width: 624
        height: 674
        title: "Dispatch And Route Health"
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
