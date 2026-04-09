pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialPanelSurface {
    id: root

    property var theme
    property var sideStatusItems: []
    property var alarmRows: []

    title: "Operations State Rail"
    subtitle: "Area health / alarm priority / event posture"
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
            Text { text: "Area status / alarm priority / event posture"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    Rectangle {
        width: parent.width
        height: 56
        radius: 12
        color: "#102131"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 12

            Rectangle {
                width: 6
                height: parent.height - 8
                radius: 3
                color: root.theme.themeWarning
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    text: "Priority Watch"
                    color: root.theme.themeText
                    font.pixelSize: 11
                    font.bold: true
                }

                Text {
                    text: "Storage instrumentation and utility inspection remain the top operators' focus."
                    color: root.theme.themeMuted
                    font.pixelSize: 10
                }
            }
        }
    }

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

            Text { text: "OPERATIONS"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Status matrix first, alarm queue second"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSideStatusPanel {
        width: parent.width
        height: 250
        title: "Area Status Matrix"
        items: root.sideStatusItems
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialAlarmTable {
        width: parent.width
        height: 282
        title: "Alarm / Event Queue"
        rows: root.alarmRows
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeSoftLine
        rowColor: "#0b1722"
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
