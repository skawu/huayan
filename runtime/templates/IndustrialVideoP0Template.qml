pragma ComponentBehavior: Bound

import QtQuick
import "../components" as IndustrialComponents
import "../qml/components/video" as VideoComponents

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
        { title: "Line A", value: "Tracked", note: "6 feeds online", tone: root.theme.themeSuccess, iconSource: "../assets/icons/monitoring/camera-cctv-realistic.svg" },
        { title: "Alarm Focus", value: "Crusher Bay", note: "dust spike / video verify", tone: root.theme.themeWarning, iconSource: "../assets/icons/monitoring/warning-triangle.svg" },
        { title: "Dispatch Link", value: "Standby", note: "gate clear / lane idle", tone: root.theme.themeAccent, iconSource: "../assets/icons/monitoring/alert-badge.svg" }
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

    VideoComponents.IndustrialVideoP0HeaderSection {
        x: 34
        y: 24
        width: parent.width - 68
        height: 88
        theme: root.theme
        statusItems: root.headerStatuses
    }

    VideoComponents.IndustrialVideoP0WallSection {
        x: 34
        y: 136
        width: 1488
        height: 694
        theme: root.theme
        tiles: root.videoTiles
    }

    VideoComponents.IndustrialVideoP0OperationsRail {
        x: 1544
        y: 136
        width: 618
        height: 694
        theme: root.theme
        monitorItems: root.monitorItems
        eventItems: root.eventItems
        alarmRows: root.alarmRows
    }

    IndustrialComponents.IndustrialVideoP0JointBand {
        x: 34
        y: 850
        width: 2126
        height: 194
        theme: root.theme
        items: [
            { title: "Joint Monitor", tone: root.theme.themeAccent, description: "Video wall, dispatch state, and alarm verification remain visible in one command lane." },
            { title: "Alarm Focus", tone: root.theme.themeWarning, description: "Critical event queue and verification list sit next to the live feeds, not below them." },
            { title: "Response Notes", tone: root.theme.themeSuccess, description: "Shift notes, route watch, and utility watch stay in the same monitoring rhythm." },
            { title: "Field Coverage", tone: root.theme.themeAccent, description: "Drive end, crusher bay, transfer split, reclaim, dispatch gate, and utility corridor are covered together." }
        ]
    }
}
