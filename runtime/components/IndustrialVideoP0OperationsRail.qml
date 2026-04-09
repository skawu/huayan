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
        subtitle: "state priority / alarm verification / event response"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        Rectangle {
            width: parent.width
            height: 42
            radius: 12
            color: "#091623"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Row {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 14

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
                            color: root.theme.themeMuted
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }
                }
            }
        }

        IndustrialComponents.IndustrialAlarmTable {
            width: parent.width
            height: 250
            title: "Priority Alarm Verification"
            rows: root.alarmRows
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }

        IndustrialComponents.IndustrialEventList {
            width: parent.width
            height: 156
            title: "Event Queue"
            events: root.eventItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            rowColor: root.theme.themeSurfaceDeep
            textColor: root.theme.themeText
        }

        IndustrialComponents.IndustrialSideStatusPanel {
            width: parent.width
            height: 194
            title: "Monitor Status"
            items: root.monitorItems
            panelColor: root.theme.themeSurfaceAlt
            lineColor: root.theme.themeSoftLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }
}
