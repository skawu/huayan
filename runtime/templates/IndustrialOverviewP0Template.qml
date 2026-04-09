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

    Rectangle {
        x: 30
        y: 24
        width: 2140
        height: 86
        radius: 18
        color: "#0a1621"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.46
    }

    IndustrialComponents.IndustrialPageHeader {
        x: 34
        y: 24
        width: 2132
        height: 86
        title: "P0 CENTRAL CONTROL OVERVIEW"
        subtitle: "Plant-wide dispatch posture / conveying summary / storage readiness / safety and alarm overview"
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
        x: 34
        y: 272
        width: 1510
        height: 542
        title: "Main Monitoring Region"
        subtitle: "Whole-plant area posture / conveying overview / storage and utility snapshots"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

        Rectangle {
            x: 0
            y: 0
            width: parent.width
            height: 430
            radius: 18
            color: root.theme.themeSurfaceAlt
            border.width: 1
            border.color: root.theme.themeSoftLine
        }

        Rectangle {
            x: 24
            y: 24
            width: parent.width - 48
            height: 34
            radius: 10
            color: "#0f2331"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Row {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 16

                Text { text: "OVERVIEW-01"; color: root.theme.themeAccent; font.pixelSize: 11; font.bold: true }
                Text { text: "Mainline / Storage / Dispatch / Utility"; color: root.theme.themeMuted; font.pixelSize: 11 }
                Text { text: "Whole-plant posture"; color: root.theme.themeText; font.pixelSize: 11; font.bold: true }
            }
        }

        Rectangle {
            x: 28
            y: 80
            width: 964
            height: 316
            radius: 18
            color: "#0a1823"
            border.width: 1
            border.color: root.theme.themeLine
        }

        Repeater {
            model: 4

            delegate: Rectangle {
                required property int index
                x: 70 + index * 220
                y: 112
                width: 1
                height: 252
                color: root.theme.themeSoftLine
                opacity: 0.38
            }
        }

        Repeater {
            model: [
                { title: "CONVEYING MAINLINE", x: 56, y: 92 },
                { title: "STORAGE AND DISPATCH", x: 550, y: 92 },
                { title: "UTILITY AND SAFETY", x: 1050, y: 92 }
            ]

            delegate: Rectangle {
                id: sectionLabel
                required property var modelData
                x: sectionLabel.modelData.x
                y: sectionLabel.modelData.y
                width: 182
                height: 24
                radius: 8
                color: "#10283a"
                border.width: 1
                border.color: root.theme.themeLine

                Text {
                    anchors.centerIn: parent
                    text: sectionLabel.modelData.title
                    color: root.theme.themeText
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }

        IndustrialComponents.IndustrialConveyorSegment {
            x: 88
            y: 162
            width: 272
            height: 78
            title: "Yard Mainline"
            statusText: "Running"
            state: "normal"
            panelColor: "#12273a"
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialEquipmentBlock {
            x: 388
            y: 142
            width: 186
            height: 122
            title: "Crusher Hub"
            subtitle: "Auto dispatch"
            state: "normal"
            panelColor: "#12273a"
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        Item {
            x: 602
            y: 164
            width: 182
            height: 92

            Rectangle {
                x: 0
                y: 6
                width: 132
                height: 24
                radius: 8
                color: "#0f2331"
                border.width: 1
                border.color: root.theme.themeSoftLine

                Text {
                    anchors.centerIn: parent
                    text: "Dispatch Link"
                    color: root.theme.themeMuted
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            IndustrialComponents.IndustrialFlowConnector {
                anchors.fill: parent
                fromPoint: Qt.point(10, 58)
                toPoint: Qt.point(170, 58)
                lineColor: root.theme.themeAccent
                thickness: 7
            }
        }

        IndustrialComponents.IndustrialSiloUnit {
            x: 786
            y: 124
            width: 176
            height: 206
            title: "Storage Bin A"
            valueText: "72%"
            levelRatio: 0.72
            state: "normal"
            panelColor: "#12273a"
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialStatusCard {
            x: 1034
            y: 138
            width: 210
            height: 98
            title: "Substation"
            value: "Healthy"
            toneColor: root.theme.themeSuccess
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialStatusCard {
            x: 1262
            y: 138
            width: 210
            height: 98
            title: "Safety Chain"
            value: "2 Inspections"
            toneColor: root.theme.themeWarning
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        Repeater {
            model: [
                { x: 76, y: 274, w: 258, h: 92, title: "Route A", value: "Dispatch online", tone: root.theme.themeAccent },
                { x: 360, y: 274, w: 258, h: 92, title: "Route B", value: "Storage ready", tone: root.theme.themeSuccess },
                { x: 644, y: 274, w: 258, h: 92, title: "Loading Posture", value: "2 bays armed", tone: root.theme.themeWarning },
                { x: 1032, y: 274, w: 210, h: 92, title: "Utility Rail", value: "Power 98%", tone: root.theme.themeAccent },
                { x: 1260, y: 274, w: 210, h: 92, title: "Alarm Focus", value: "Storage / Utility", tone: root.theme.themeWarning }
            ]

            delegate: Rectangle {
                id: overviewCard
                required property var modelData
                x: overviewCard.modelData.x
                y: overviewCard.modelData.y
                width: overviewCard.modelData.w
                height: overviewCard.modelData.h
                radius: 14
                color: "#0b1722"
                border.width: 1
                border.color: root.theme.themeSoftLine

                Column {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    Row {
                        spacing: 8

                        Rectangle {
                            width: 8
                            height: 18
                            radius: 4
                            color: overviewCard.modelData.tone
                        }

                        Text {
                            text: overviewCard.modelData.title
                            color: root.theme.themeMuted
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }

                    Text {
                        text: overviewCard.modelData.value
                        color: root.theme.themeText
                        font.pixelSize: 18
                        font.bold: true
                    }
                }
            }
        }
    }

    IndustrialComponents.IndustrialPanelSurface {
        x: 1570
        y: 132
        width: 594
        height: 682
        title: "Dispatch / Alarm Summary"
        subtitle: "Area health / event posture / operator summary"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        IndustrialComponents.IndustrialSideStatusPanel {
            width: parent.width
            height: 282
            title: "Area Status"
            items: root.sideStatusItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialAlarmTable {
            width: parent.width
            height: 314
            title: "Alarm / Event Rail"
            rows: root.alarmRows
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }

    IndustrialComponents.IndustrialSummaryStrip {
        x: 34
        y: 842
        width: 2130
        height: 198
        items: root.bottomSummaryItems
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
