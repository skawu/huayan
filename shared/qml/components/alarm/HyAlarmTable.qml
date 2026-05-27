pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: "告警列表"
    property var rows: []
    property color panelColor: ThemeTokens.colorBgSurface
    property color lineColor: ThemeTokens.colorBorder
    property color rowColor: ThemeTokens.colorBgPanel
    property color rowAltColor: "#1A2540"
    property color textColor: ThemeTokens.colorTextPrimary
    property color mutedTextColor: ThemeTokens.colorTextSecondary
    readonly property var normalizedRows: normalizeRows(rows)

    function normalizeRows(inputRows) {
        if (Array.isArray(inputRows))
            return inputRows
        if (inputRows && Array.isArray(inputRows.items))
            return inputRows.items
        if (inputRows && Array.isArray(inputRows.rows))
            return inputRows.rows
        return []
    }

    function severityColor(sev) {
        if (sev === "alarm" || sev === "critical" || sev === "danger") return "#FF4444"
        if (sev === "warning") return "#FFA500"
        if (sev === "info")    return "#2196F3"
        return "#9E9E9E"
    }

    function severityBg(sev) {
        if (sev === "alarm" || sev === "critical" || sev === "danger") return "#2D1B28"
        if (sev === "warning") return "#2D2818"
        if (sev === "info")    return "#0D47A1"
        return "#1A2540"
    }

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Row {
            spacing: 10

            Rectangle {
                width: 4
                height: 18
                radius: 2
                color: "#FF4444"
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: root.title
                color: root.textColor
                font.pixelSize: 16
                font.family: ThemeTokens.fontHeading
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Rectangle {
            width: parent.width
            height: 32
            radius: 6
            color: "#1A293F"

            Row {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Text { text: "等级"; width: 40; color: root.mutedTextColor; font.pixelSize: 10; font.family: ThemeTokens.fontBody; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "时间"; width: 56; color: root.mutedTextColor; font.pixelSize: 10; font.family: ThemeTokens.fontBody; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "标签"; width: 72; color: root.mutedTextColor; font.pixelSize: 10; font.family: ThemeTokens.fontBody; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "消息"; width: parent.width - 212; color: root.mutedTextColor; font.pixelSize: 10; font.family: ThemeTokens.fontBody; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
            }
        }

        Repeater {
            model: root.normalizedRows

            delegate: Rectangle {
                id: alarmRow
                required property var modelData
                required property int index
                width: parent.width
                height: 38
                radius: 6
                color: index % 2 === 0 ? root.rowColor : root.rowAltColor

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8

                    Rectangle {
                        width: 40
                        height: 20
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: severityBg(alarmRow.modelData.severity || alarmRow.modelData.state || "")
                        border.width: 1
                        border.color: severityColor(alarmRow.modelData.severity || alarmRow.modelData.state || "")

                        Text {
                            anchors.centerIn: parent
                            text: (alarmRow.modelData.severity || alarmRow.modelData.state || "?").charAt(0).toUpperCase()
                            color: severityColor(alarmRow.modelData.severity || alarmRow.modelData.state || "")
                            font.pixelSize: 10
                            font.family: ThemeTokens.fontBody
                            font.bold: true
                        }
                    }

                    Text {
                        width: 56
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.time ? alarmRow.modelData.time : "--:--"
                        color: root.mutedTextColor
                        font.pixelSize: 11
                        font.family: ThemeTokens.fontBody
                    }

                    Text {
                        width: 72
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.tag ? alarmRow.modelData.tag : "TAG"
                        color: root.textColor
                        font.pixelSize: 11
                        font.family: ThemeTokens.fontBody
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width - 212
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.message ? alarmRow.modelData.message : "No alarm message."
                        color: "#CBD5E1"
                        font.pixelSize: 11
                        font.family: ThemeTokens.fontBody
                        elide: Text.ElideRight
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: parent.color = "#233150"
                    onExited: parent.color = index % 2 === 0 ? root.rowColor : root.rowAltColor
                }
            }
        }
    }
}
