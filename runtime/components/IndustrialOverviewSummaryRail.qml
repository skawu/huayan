pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialPanelSurface {
    id: root

    property var theme
    property var sideStatusItems: []
    property var alarmRows: []

    title: "Operations State Rail"
    subtitle: "State priority / alarm queue / event posture"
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

            Text { text: "STATE RAIL"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Status first / alarms second / events third"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    Rectangle {
        width: parent.width
        height: 48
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
                    text: "Storage instrumentation and utility inspection remain the first operator focus."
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

            Text { text: "RAIL ORDER"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Status matrix  |  alarm queue  |  event posture"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    Rectangle {
        width: parent.width
        height: 38
        radius: 10
        color: "#0d1d2b"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 16

            Text { text: "ACTIVE 03"; color: root.theme.themeWarning; font.pixelSize: 10; font.bold: true }
            Text { text: "WATCH 02"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "EVENT FLOW STABLE"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSideStatusPanel {
        width: parent.width
        height: 202
        title: "Area Status Matrix"
        items: root.sideStatusItems
        panelColor: root.theme.themeSurfaceAlt
        lineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }

    IndustrialComponents.IndustrialAlarmTable {
        width: parent.width
        height: 330
        title: "Priority Alarm / Event Queue"
        rows: root.alarmRows
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeSoftLine
        rowColor: "#0b1722"
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
