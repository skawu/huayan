pragma ComponentBehavior: Bound

import QtQuick

import "../components" as IndustrialComponents

Item {
    id: root

    property var theme
    property var monitorItems: []
    property var eventItems: []
    property var alarmRows: []

    anchors.fill: parent

    IndustrialComponents.IndustrialPanelSurface {
        anchors.fill: parent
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
}
