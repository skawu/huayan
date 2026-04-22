pragma ComponentBehavior: Bound

import QtQuick
import "../common" as CommonComponents
import "../legacy" as LegacyComponents
import "../../theme" as Theme

Item {
    id: root

    property var theme
    property var monitorItems: []
    property var eventItems: []
    property var alarmRows: []
    readonly property var tokens: Theme.HyDesignTokens {}

    anchors.fill: parent

    LegacyComponents.IndustrialPanelSurface {
        anchors.fill: parent
        title: "Operations Rail"
        subtitle: "state priority / alarm verification / event response"
        panelColor: root.tokens.colorBgPanel
        lineColor: root.tokens.colorBorder
        titleColor: root.tokens.colorTextPrimary
        subtitleColor: root.tokens.colorTextSecondary

        Rectangle {
            width: parent.width
            height: 42
            radius: root.tokens.radiusMd
            color: root.tokens.colorBgBase
            border.width: root.tokens.borderThin
            border.color: root.tokens.colorBorderSoft

            Row {
                anchors.fill: parent
                anchors.margins: root.tokens.spaceMd
                spacing: root.tokens.spaceLg

                Repeater {
                    model: [
                        { title: "P1", note: "alarm verify", tone: root.theme.themeDanger },
                        { title: "P2", note: "event queue", tone: root.theme.themeWarning },
                        { title: "P3", note: "area status", tone: root.theme.themeAccent }
                    ]

                    delegate: Row {
                        id: railPriorityItem
                        required property var modelData
                        spacing: 8

                        Rectangle {
                            width: 10
                            height: 10
                            radius: 5
                            anchors.verticalCenter: parent.verticalCenter
                            color: railPriorityItem.modelData.tone
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: railPriorityItem.modelData.title + "  " + railPriorityItem.modelData.note
                            color: root.tokens.colorTextSecondary
                            font.pixelSize: root.tokens.fontSm
                            font.bold: true
                        }
                    }
                }
            }
        }

        CommonComponents.IndustrialAlarmTable {
            width: parent.width
            height: 250
            title: "Priority Alarm Verification"
            rows: root.alarmRows
            panelColor: root.tokens.colorBgBase
            lineColor: root.tokens.colorBorderSoft
            rowColor: root.tokens.colorBgPanel
            textColor: root.tokens.colorTextPrimary
            mutedTextColor: root.tokens.colorTextSecondary
        }

        LegacyComponents.IndustrialEventList {
            width: parent.width
            height: 156
            title: "Event Queue"
            events: root.eventItems
            panelColor: root.tokens.colorBgPanelAlt
            lineColor: root.tokens.colorBorderSoft
            rowColor: root.tokens.colorBgBase
            textColor: root.tokens.colorTextPrimary
        }

        LegacyComponents.IndustrialSideStatusPanel {
            width: parent.width
            height: 194
            title: "Monitor Status"
            items: root.monitorItems
            panelColor: root.tokens.colorBgPanelAlt
            lineColor: root.tokens.colorBorderSoft
            textColor: root.tokens.colorTextPrimary
            mutedTextColor: root.tokens.colorTextSecondary
        }
    }
}
