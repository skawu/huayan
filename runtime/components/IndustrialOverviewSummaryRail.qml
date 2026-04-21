pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents
import "../qml/theme" as Theme

IndustrialComponents.IndustrialPanelSurface {
    id: root

    property var theme
    property var sideStatusItems: []
    property var alarmRows: []
    property var tokens: Theme.HyDesignTokens {}

    title: "Operations State Rail"
    subtitle: "State priority / alarm queue / event posture"
    panelColor: root.tokens.colorBgPanel
    lineColor: root.tokens.colorBorder
    titleColor: root.tokens.colorTextPrimary
    subtitleColor: root.tokens.colorTextSecondary

    Rectangle {
        width: parent.width
        height: 24
        radius: root.tokens.radiusSm
        color: root.tokens.colorBgPanelAlt
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: root.tokens.spaceMd
            spacing: root.tokens.spaceLg

            Text { text: "STATE RAIL"; color: root.tokens.colorAccent; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "Status first / alarms second / events third"; color: root.tokens.colorTextSecondary; font.pixelSize: root.tokens.fontXs }
        }
    }

    Rectangle {
        width: parent.width
        height: 48
        radius: root.tokens.radiusMd
        color: root.tokens.colorBgPanel
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft

        Row {
            anchors.fill: parent
            anchors.margins: root.tokens.spaceMd
            spacing: root.tokens.spaceMd

            Rectangle {
                width: 6
                height: parent.height - root.tokens.spaceLg
                radius: 3
                color: root.tokens.colorWarning
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    text: "Priority Watch"
                    color: root.tokens.colorTextPrimary
                    font.pixelSize: root.tokens.fontSm
                    font.bold: true
                }

                Text {
                    text: "Storage instrumentation and utility inspection remain the first operator focus."
                    color: root.tokens.colorTextSecondary
                    font.pixelSize: root.tokens.fontXs
                }
            }
        }
    }

    Rectangle {
        width: parent.width
        height: 24
        radius: root.tokens.radiusSm
        color: root.tokens.colorBgPanelAlt
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: root.tokens.spaceMd
            spacing: root.tokens.spaceLg

            Text { text: "RAIL ORDER"; color: root.tokens.colorAccent; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "Status matrix  |  alarm queue  |  event posture"; color: root.tokens.colorTextSecondary; font.pixelSize: root.tokens.fontXs }
        }
    }

    Rectangle {
        width: parent.width
        height: 38
        radius: root.tokens.radiusMd
        color: root.tokens.colorBgPanel
        border.width: root.tokens.borderThin
        border.color: root.tokens.colorBorderSoft

        Row {
            anchors.fill: parent
            anchors.margins: root.tokens.spaceMd
            spacing: root.tokens.spaceLg

            Text { text: "ACTIVE 03"; color: root.tokens.colorWarning; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "WATCH 02"; color: root.tokens.colorAccent; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "EVENT FLOW STABLE"; color: root.tokens.colorTextSecondary; font.pixelSize: root.tokens.fontXs }
        }
    }

    IndustrialComponents.IndustrialSideStatusPanel {
        width: parent.width
        height: 202
        title: "Area Status Matrix"
        items: root.sideStatusItems
        panelColor: root.tokens.colorBgPanelAlt
        lineColor: root.tokens.colorBorderSoft
        textColor: root.tokens.colorTextPrimary
        mutedTextColor: root.tokens.colorTextSecondary
    }

    IndustrialComponents.IndustrialAlarmTable {
        width: parent.width
        height: 330
        title: "Priority Alarm / Event Queue"
        rows: root.alarmRows
        panelColor: root.tokens.colorBgBase
        lineColor: root.tokens.colorBorderSoft
        rowColor: root.tokens.colorBgPanel
        textColor: root.tokens.colorTextPrimary
        mutedTextColor: root.tokens.colorTextSecondary
    }
}
