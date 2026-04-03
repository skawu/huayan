pragma ComponentBehavior: Bound

import QtQuick
import "../components" as Industrial

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "System", value: "Utilities", tone: theme.themeAccent },
        { title: "Domain", value: "Boiler", tone: theme.themeSuccess },
        { title: "Alerts", value: "03", tone: theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 300, h: 132, title: "Steam Pressure", value: "4.2", unit: "MPa", tone: theme.themeAccent },
        { x: 356, y: 134, w: 300, h: 132, title: "Outlet Temp", value: "368", unit: "°C", tone: theme.themeWarning },
        { x: 676, y: 134, w: 300, h: 132, title: "Pump Group", value: "06", unit: "online", tone: theme.themeSuccess }
    ]
    readonly property var summaryCards: [
        { title: "Boiler Health", value: "Nominal", tone: theme.themeSuccess },
        { title: "Circulation", value: "Stable", tone: theme.themeAccent },
        { title: "Inspection", value: "2 due", tone: theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:24  Pump P-03 vibration trending", tone: theme.themeWarning },
        { line: "18:27  Heat loop efficiency nominal", tone: theme.themeSuccess },
        { line: "18:31  Manual check pending at valve group", tone: theme.themeDanger },
        { line: "18:35  Gas pressure stable", tone: theme.themeAccent }
    ]
    readonly property var summaryStripItems: [
        { title: "System Notes", tone: theme.themeAccent, description: "Detail pages can emphasize one system or equipment domain with denser metric layouts." },
        { title: "Maintenance Tasks", tone: theme.themeWarning, description: "This layout favors stacked status blocks, lists, and localized equipment clusters." },
        { title: "Alarm Context", tone: theme.themeDanger, description: "Bottom strip remains reusable for issue context, shifts, and handover items." },
        { title: "Shift Snapshot", tone: theme.themeSuccess, description: "Template is aimed at device domain dashboards and subsystem monitoring pages." }
    ]

    anchors.fill: parent

    Industrial.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "UTILITY SYSTEM DETAIL"
        subtitle: "Pump / boiler / valve / loop status aggregation"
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
        y: 288
        width: 1280
        height: 518
        title: "Equipment Domain Focus"
        subtitle: "Subsystem metrics / unit status / compact equipment cluster"
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccentSoft
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted

        Row {
            width: parent.width
            height: 420
            spacing: 16

            Column {
                width: 520
                height: parent.height
                spacing: 16

                Repeater {
                    model: [
                        { title: "Feedwater Pumps", value: "5/6 online", tone: theme.themeSuccess },
                        { title: "Valve Train", value: "1 manual", tone: theme.themeWarning },
                        { title: "Heat Loop", value: "Normal", tone: theme.themeAccent }
                    ]

                    delegate: Industrial.IndustrialStatusCard {
                        required property var modelData
                        width: parent.width
                        height: 112
                        title: modelData.title
                        value: modelData.value
                        toneColor: modelData.tone
                        panelColor: theme.themeSurfaceAlt
                        lineColor: theme.themeSoftLine
                        textColor: theme.themeText
                        mutedTextColor: theme.themeMuted
                    }
                }
            }

            Rectangle {
                width: 728
                height: parent.height
                radius: 18
                color: "#0a1824"
                border.width: 1
                border.color: theme.themeSoftLine

                Industrial.IndustrialEquipmentBlock {
                    x: 34; y: 42; width: 176; height: 120
                    title: "Pump P-01"; subtitle: "Primary loop"; state: "normal"; iconSource: "qrc:/runtime/assets/icons/motor.svg"
                    panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
                }
                Industrial.IndustrialEquipmentBlock {
                    x: 246; y: 42; width: 176; height: 120
                    title: "Pump P-02"; subtitle: "Primary loop"; state: "normal"; iconSource: "qrc:/runtime/assets/icons/motor.svg"
                    panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
                }
                Industrial.IndustrialEquipmentBlock {
                    x: 458; y: 42; width: 176; height: 120
                    title: "Boiler"; subtitle: "Main unit"; state: "stopped"; iconSource: "qrc:/runtime/assets/icons/gauge.svg"
                    panelColor: theme.themeSurfaceAlt; lineColor: theme.themeLine; textColor: theme.themeText; mutedTextColor: theme.themeMuted
                }
                Industrial.IndustrialFlowConnector {
                    fromPoint: Qt.point(210, 102)
                    toPoint: Qt.point(246, 102)
                    lineColor: theme.themeAccent
                    thickness: 6
                }
                Industrial.IndustrialFlowConnector {
                    fromPoint: Qt.point(422, 102)
                    toPoint: Qt.point(458, 102)
                    lineColor: theme.themeWarning
                    thickness: 6
                }

                Industrial.IndustrialEventList {
                    x: 34
                    y: 206
                    width: 600
                    height: 166
                    title: "Domain Event Feed"
                    events: root.alarmEvents
                    panelColor: theme.themeSurfaceDeep
                    lineColor: theme.themeSoftLine
                    rowColor: "#0b1722"
                    textColor: theme.themeText
                }
            }
        }
    }

    Rectangle {
        x: 1340
        y: 134
        width: 822
        height: 672
        radius: 22
        color: theme.themeSurface
        border.width: 1
        border.color: theme.themeLine

        Column {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 12

            Text { text: "System Summary"; color: theme.themeText; font.pixelSize: 20; font.bold: true }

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
                height: 244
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
