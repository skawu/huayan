pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Feeds", value: "08 live", tone: root.theme.themeAccent },
        { title: "Events", value: "12 queued", tone: root.theme.themeWarning },
        { title: "Response", value: "01 critical", tone: root.theme.themeDanger }
    ]
    readonly property var videoTiles: [
        { title: "Mainline Head", statusText: "Live", footerText: "Cam-01  Drive end / route handoff", state: "online" },
        { title: "Crusher Bay", statusText: "Alarm", footerText: "Cam-02  Dust and overload watch", state: "alarm" },
        { title: "Transfer Chute", statusText: "Live", footerText: "Cam-03  Split core / feeder monitor", state: "online" },
        { title: "Silo Reclaim", statusText: "Live", footerText: "Cam-04  Reclaim and discharge view", state: "online" },
        { title: "Dispatch Gate", statusText: "Offline", footerText: "Cam-05  Vehicle lane / gate reset", state: "offline" },
        { title: "Utility Corridor", statusText: "Live", footerText: "Cam-06  Pump and fan station", state: "online" }
    ]
    readonly property var monitorItems: [
        { title: "Line A", value: "Tracked", note: "6 feeds online", tone: root.theme.themeSuccess, iconSource: "qrc:/runtime/assets/icons/camera-cctv-realistic.svg" },
        { title: "Alarm Focus", value: "Crusher Bay", note: "dust spike / video verify", tone: root.theme.themeWarning, iconSource: "qrc:/runtime/assets/icons/warning-triangle.svg" },
        { title: "Dispatch Link", value: "Standby", note: "gate clear / lane idle", tone: root.theme.themeAccent, iconSource: "qrc:/runtime/assets/icons/alert-badge.svg" }
    ]
    readonly property var eventItems: [
        { line: "18:24  CR-02 dust envelope high", tone: root.theme.themeWarning },
        { line: "18:26  Cam-05 link recovered", tone: root.theme.themeAccent },
        { line: "18:28  Dispatch lane clear", tone: root.theme.themeSuccess },
        { line: "18:31  Reclaim vibration stable", tone: root.theme.themeSuccess }
    ]
    readonly property var alarmRows: [
        { time: "18:24", tag: "CR-02", message: "Dust envelope threshold exceeded", state: "alarm" },
        { time: "18:27", tag: "Cam-05", message: "Link restored after short outage", state: "normal" },
        { time: "18:29", tag: "Gate-01", message: "Dispatch lane clear", state: "normal" },
        { time: "18:32", tag: "Reclaim", message: "Storage reclaim vibration nominal", state: "normal" }
    ]

    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#07111b" }
            GradientStop { position: 0.62; color: "#08131e" }
            GradientStop { position: 1.0; color: "#061019" }
        }
    }

    IndustrialComponents.IndustrialPageHeader {
        x: 34
        y: 24
        width: parent.width - 68
        height: 88
        title: "JOINT VIDEO COMMAND"
        subtitle: "video wall / alarm verification / operator response / field dispatch coordination"
        statusItems: root.headerStatuses
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccent
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
        statusPanelColor: root.theme.themeSurfaceAlt
        statusLineColor: root.theme.themeSoftLine
    }

    IndustrialComponents.IndustrialPanelSurface {
        x: 36
        y: 136
        width: 1422
        height: 706
        title: "Joint Video Wall"
        subtitle: "line watch / split watch / reclaim watch / dispatch watch"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        Grid {
            columns: 3
            rowSpacing: 14
            columnSpacing: 14

            Repeater {
                model: root.videoTiles

                delegate: IndustrialComponents.IndustrialVideoTile {
                    required property var modelData
                    width: 452
                    height: 256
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

    IndustrialComponents.IndustrialPanelSurface {
        x: 1482
        y: 136
        width: 680
        height: 706
        title: "Operations Rail"
        subtitle: "state / alarm / event response"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        IndustrialComponents.IndustrialSideStatusPanel {
            width: parent.width
            height: 240
            title: "Monitor Status"
            items: root.monitorItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialEventList {
            width: parent.width
            height: 168
            title: "Event Queue"
            events: root.eventItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            rowColor: root.theme.themeSurfaceDeep
            textColor: root.theme.themeText
        }

        IndustrialComponents.IndustrialAlarmTable {
            width: parent.width
            height: 224
            title: "Alarm Verification List"
            rows: root.alarmRows
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }

    IndustrialComponents.IndustrialSummaryStrip {
        x: 36
        y: 864
        width: 2126
        height: 180
        items: [
            { title: "Joint Monitor", tone: root.theme.themeAccent, description: "Video wall, dispatch state, and alarm verification remain visible in one command lane." },
            { title: "Alarm Focus", tone: root.theme.themeWarning, description: "Critical event queue and verification list sit next to the live feeds, not below them." },
            { title: "Response Notes", tone: root.theme.themeSuccess, description: "Shift notes, route watch, and utility watch stay in the same monitoring rhythm." },
            { title: "Field Coverage", tone: root.theme.themeAccent, description: "Drive end, crusher bay, transfer split, reclaim, dispatch gate, and utility corridor are covered together." }
        ]
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
