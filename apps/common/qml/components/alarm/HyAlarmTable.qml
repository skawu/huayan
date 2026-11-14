pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: "告警列表"
    property var rows: []
    property color panelColor: HyThemeTokens.colorBgSurface
    property color lineColor: HyThemeTokens.colorBorder
    property color rowColor: HyThemeTokens.colorAccentSoft
    property color rowAltColor: HyThemeTokens.colorBgSurface
    property color textColor: HyThemeTokens.colorTextPrimary
    property color mutedTextColor: HyThemeTokens.statusText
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
        // PCS7 专用面（HR-06 D107-a：语义色保留 PCS7 专用面 ⇒ 告警面视觉不变）
        if (sev === "critical") return HyThemeTokens.pcs7CriticalRed
        if (sev === "warning") return HyThemeTokens.pcs7WarningYellow
        if (sev === "normal") return HyThemeTokens.pcs7NormalGreen
        return HyThemeTokens.colorTextMuted
    }

    function severityBg(sev) {
        // PCS7 专用面；`pcs7*Soft` 为本次补齐（原引用 colorWarningSoft/colorSuccessSoft 从未定义）
        if (sev === "critical") return HyThemeTokens.pcs7CriticalRedSoft
        if (sev === "warning") return HyThemeTokens.pcs7WarningYellowSoft
        if (sev === "normal") return HyThemeTokens.pcs7NormalGreenSoft
        return HyThemeTokens.colorBgSurface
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
                color: HyThemeTokens.colorDanger
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: root.title
                color: root.textColor
                font.pixelSize: 16
                font.family: "Noto Sans SC"
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Rectangle {
            width: parent.width
            height: 32
            radius: 6
            color: HyThemeTokens.colorBorderSoft

            Row {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Text { text: "等级"; width: 40; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "时间"; width: 56; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "标签"; width: 72; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "消息"; width: parent.width - 212; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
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
                            font.family: "Noto Sans SC"
                            font.bold: true
                        }
                    }

                    Text {
                        width: 56
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.time ? alarmRow.modelData.time : "--:--"
                        color: root.mutedTextColor
                        font.pixelSize: 11
                        font.family: "Noto Sans SC"
                    }

                    Text {
                        width: 72
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.tag ? alarmRow.modelData.tag : "TAG"
                        color: root.textColor
                        font.pixelSize: 11
                        font.family: "Noto Sans SC"
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width - 212
                        anchors.verticalCenter: parent.verticalCenter
                        text: alarmRow.modelData.message ? alarmRow.modelData.message : "No alarm message."
                        color: HyThemeTokens.colorTextPrimary
                        font.pixelSize: 11
                        font.family: "Noto Sans SC"
                        elide: Text.ElideRight
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: parent.color = HyThemeTokens.colorBorder
                    onExited: parent.color = index % 2 === 0 ? root.rowColor : root.rowAltColor
                }
            }
        }
    }
}
