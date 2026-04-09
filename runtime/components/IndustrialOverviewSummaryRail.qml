pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialPanelSurface {
    id: root

    property var theme
    property var sideStatusItems: []
    property var alarmRows: []

    title: "State / Alarm Rail"
    subtitle: "Area health / event posture / dispatch emphasis"
    panelColor: root.theme.themeSurface
    lineColor: root.theme.themeLine
    titleColor: root.theme.themeText
    subtitleColor: root.theme.themeMuted

    Rectangle {
        width: parent.width
        height: 24
        radius: 8
        color: "#102335"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 10
            spacing: 12

            Text { text: "RAIL"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Area status / alarm queue / event posture"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSideStatusPanel {
        width: parent.width
        height: 282
        title: "Area Status Matrix"
        items: root.sideStatusItems
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialAlarmTable {
        width: parent.width
        height: 314
        title: "Alarm / Event Queue"
        rows: root.alarmRows
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeSoftLine
        rowColor: "#0b1722"
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
