pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/process" as ProcessComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "System", value: "Utilities", tone: root.theme.themeAccent },
        { title: "Domain", value: "Boiler", tone: root.theme.themeSuccess },
        { title: "Alerts", value: "03", tone: root.theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 300, h: 132, title: "Steam Pressure", value: "4.2", unit: "MPa", tone: root.theme.themeAccent },
        { x: 356, y: 134, w: 300, h: 132, title: "Outlet Temp", value: "368", unit: "°C", tone: root.theme.themeWarning },
        { x: 676, y: 134, w: 300, h: 132, title: "Pump Group", value: "06", unit: "online", tone: root.theme.themeSuccess }
    ]
    readonly property var summaryCards: [
        { title: "Boiler Health", value: "Nominal", tone: root.theme.themeSuccess },
        { title: "Circulation", value: "Stable", tone: root.theme.themeAccent },
        { title: "Inspection", value: "2 due", tone: root.theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:24  Pump P-03 vibration trending", tone: root.theme.themeWarning },
        { line: "18:27  Heat loop efficiency nominal", tone: root.theme.themeSuccess },
        { line: "18:31  Manual check pending at valve group", tone: root.theme.themeDanger },
        { line: "18:35  Gas pressure stable", tone: root.theme.themeAccent }
    ]
    readonly property var summaryStripItems: [
        { title: "System Notes", tone: root.theme.themeAccent, description: "Detail pages can emphasize one system or equipment domain with denser metric layouts." },
        { title: "Maintenance Tasks", tone: root.theme.themeWarning, description: "This layout favors stacked status blocks, lists, and localized equipment clusters." },
        { title: "Alarm Context", tone: root.theme.themeDanger, description: "Bottom strip remains reusable for issue context, shifts, and handover items." },
        { title: "Shift Snapshot", tone: root.theme.themeSuccess, description: "Template is aimed at device domain dashboards and subsystem monitoring pages." }
    ]

    anchors.fill: parent

    CommonComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 86
        title: "UTILITY SYSTEM DETAIL"
        subtitle: "Pump / boiler / valve / loop status aggregation"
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
        y: 288
        width: 1280
        height: 518
        title: "Equipment Domain Focus"
        subtitle: "Subsystem metrics / unit status / compact equipment cluster"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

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
                        { title: "Feedwater Pumps", value: "5/6 online", tone: root.theme.themeSuccess },
                        { title: "Valve Train", value: "1 manual", tone: root.theme.themeWarning },
                        { title: "Heat Loop", value: "Normal", tone: root.theme.themeAccent }
                    ]

                    delegate: CommonComponents.IndustrialStatusCard {
                        required property var modelData
                        width: parent.width
                        height: 112
                        title: modelData.title
                        value: modelData.value
                        toneColor: modelData.tone
                        panelColor: root.theme.themeSurfaceAlt
                        lineColor: root.theme.themeSoftLine
                        textColor: root.theme.themeText
                        mutedTextColor: root.theme.themeMuted
                    }
                }
            }

            CommonComponents.IndustrialPanelSurface {
                width: 728
                height: parent.height
                panelColor: "#0a1824"
                lineColor: root.theme.themeSoftLine

                Item {
                    width: parent.width
                    height: 392

                    ProcessComponents.HyIndustrialEquipmentBlock {
                        x: 34; y: 42; width: 176; height: 120
                        title: "Pump P-01"; subtitle: "Primary loop"; state: "normal"; iconSource: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg"
                        panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
                    }
                    ProcessComponents.HyIndustrialEquipmentBlock {
                        x: 246; y: 42; width: 176; height: 120
                        title: "Pump P-02"; subtitle: "Primary loop"; state: "normal"; iconSource: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg"
                        panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
                    }
                    ProcessComponents.HyIndustrialEquipmentBlock {
                        x: 458; y: 42; width: 176; height: 120
                        title: "Boiler"; subtitle: "Main unit"; state: "stopped"; iconSource: "qrc:/assets/primitives/devices/drive/device-motor.svg"
                        panelColor: root.theme.themeSurfaceAlt; lineColor: root.theme.themeLine; textColor: root.theme.themeText; mutedTextColor: root.theme.themeMuted
                    }
                    ProcessComponents.HyIndustrialFlowConnector {
                        fromPoint: Qt.point(210, 102)
                        toPoint: Qt.point(246, 102)
                        lineColor: root.theme.themeAccent
                        thickness: 6
                    }
                    ProcessComponents.HyIndustrialFlowConnector {
                        fromPoint: Qt.point(422, 102)
                        toPoint: Qt.point(458, 102)
                        lineColor: root.theme.themeWarning
                        thickness: 6
                    }
                }

                CommonComponents.HyIndustrialEventList {
                    width: 600
                    height: 166
                    title: "Domain Event Feed"
                    events: root.alarmEvents
                    panelColor: root.theme.themeSurfaceDeep
                    lineColor: root.theme.themeSoftLine
                    rowColor: "#0b1722"
                    textColor: root.theme.themeText
                }
            }
        }
    }

    CommonComponents.IndustrialPanelSurface {
        x: 1340
        y: 134
        width: 822
        height: 672
        title: "System Summary"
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
            height: 244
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
