pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialPanelSurface {
    id: root

    property var theme
    property var sideStatusItems: []
    property var alarmRows: []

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
