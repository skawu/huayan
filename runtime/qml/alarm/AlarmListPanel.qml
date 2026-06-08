pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../theme/HyDesignTokens.qml"

/*!
    \qmltype AlarmListPanel
    \brief Alarm list display panel for the Huayan Runtime dashboard.

    Shows active alarms with time, severity level, tag source, and description.
    Supports acknowledge button, auto-refresh via binding to alarmManager.

    Connects to a C++ AlarmManager context property named \c alarmManager.
*/

Rectangle {
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Panel title
    property string title: "告警列表"

    /// Placeholder text when no alarms
    property string emptyText: "暂无活动告警"

    /// Maximum visible alarm entries (0 = no limit)
    property int maxVisible: 0

    /// Reference to the AlarmManager context property
    property var alarmManager: null

    /// Background colors
    property color panelColor: "#0D1B2A"
    property color borderColor: "#1B2838"
    property color headerColor: "#0A1628"
    property color rowColor: "#0F1F2F"
    property color rowAltColor: "#142838"
    property color textColor: "#E0E0E0"
    property color mutedTextColor: "#7E97AC"
    property color ackColor: "#4CAF50"
    property color criticalColor: "#F44336"
    property color warningColor: "#FFA500"
    property color emergencyColor: "#D32F2F"

    // ── Signals ────────────────────────────────────────────────

    /// Emitted when user clicks acknowledge on an alarm
    signal acknowledgeRequested(string eventId)

    /// Emitted when user clicks acknowledge all
    signal acknowledgeAllRequested()

    // ── Visual ─────────────────────────────────────────────────

    radius: 8
    color: panelColor
    border.width: 1
    border.color: borderColor

    Column {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // ── Header ────────────────────────────────────────────
        Rectangle {
            width: parent.width
            height: 36
            radius: 6
            color: headerColor

            Row {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8

                // Title bar
                Rectangle {
                    width: 4
                    height: 18
                    radius: 2
                    color: root.criticalColor
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: root.title
                    color: root.textColor
                    font.pixelSize: 14
                    font.bold: true
                    font.family: "Noto Sans SC"
                    anchors.verticalCenter: parent.verticalCenter
                }

                // Unacknowledged count badge
                Rectangle {
                    visible: alarmManager && alarmManager.unacknowledgedCount > 0
                    width: badgeText.width + 12
                    height: 20
                    radius: 10
                    color: root.criticalColor
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        id: badgeText
                        anchors.centerIn: parent
                        text: alarmManager ? alarmManager.unacknowledgedCount : "0"
                        color: "white"
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                Item { width: 1; height: 1; Layout.fillWidth: true }

                // Acknowledge all button
                Rectangle {
                    id: ackAllBtn
                    width: ackAllText.width + 16
                    height: 24
                    radius: 4
                    color: "#1B5E20"
                    visible: alarmManager && alarmManager.unacknowledgedCount > 0
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        id: ackAllText
                        anchors.centerIn: parent
                        text: "全部确认"
                        color: "#A5D6A7"
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (alarmManager) {
                                alarmManager.acknowledgeAll()
                                root.acknowledgeAllRequested()
                            }
                        }
                    }
                }

                // Refresh button
                Rectangle {
                    id: refreshBtn
                    width: 24
                    height: 24
                    radius: 4
                    color: "#1A293F"
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        anchors.centerIn: parent
                        text: "↻"
                        color: root.mutedTextColor
                        font.pixelSize: 14
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            // Forces re-evaluation by setting alarmManager.reload
                            if (alarmManager) {
                                alarmManager.loadFromDisk()
                            }
                        }
                    }
                }
            }
        }

        // ── Column headers ─────────────────────────────────────
        Rectangle {
            width: parent.width
            height: 28
            radius: 4
            color: "#1A293F"
            visible: alarmManager && alarmManager.activeAlarms.length > 0

            Row {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8

                Text { text: "等级"; width: 40; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "时间"; width: 56; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "标签"; width: parent.width * 0.2; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "消息"; width: parent.width * 0.35; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "操作"; width: 50; color: root.mutedTextColor; font.pixelSize: 10; font.family: "Noto Sans SC"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
            }
        }

        // ── Alarm list ─────────────────────────────────────────
        ListView {
            id: alarmListView
            width: parent.width
            height: parent.height - 44 - (headerRow.visible ? 28 : 0) - (emptyTextItem.visible ? 0 : 0)
            clip: true
            spacing: 2

            model: {
                if (!alarmManager) return []
                var alerts = alarmManager.activeAlarms
                if (root.maxVisible > 0 && alerts.length > root.maxVisible) {
                    return alerts.slice(0, root.maxVisible)
                }
                return alerts
            }

            delegate: Rectangle {
                id: alarmRow
                required property var modelData
                required property int index
                width: alarmListView.width
                height: 42
                radius: 4
                color: {
                    if (!modelData.acknowledged) {
                        var sev = modelData.severity || ""
                        if (sev === "emergency") return "#3D0000"
                        if (sev === "critical") return "#2A1500"
                        return index % 2 === 0 ? root.rowColor : root.rowAltColor
                    }
                    return index % 2 === 0 ? root.rowColor : root.rowAltColor
                }

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 8

                    // Severity indicator
                    Rectangle {
                        width: 40
                        height: 22
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: severityBg(modelData.severity || "warning")
                        border.width: 1
                        border.color: severityColor(modelData.severity || "warning")

                        Text {
                            anchors.centerIn: parent
                            text: severityLabel(modelData.severity || "warning")
                            color: severityColor(modelData.severity || "warning")
                            font.pixelSize: 10
                            font.family: "Noto Sans SC"
                            font.bold: true
                        }
                    }

                    // Timestamp
                    Text {
                        width: 56
                        anchors.verticalCenter: parent.verticalCenter
                        text: formatTimestamp(modelData.timestamp || 0)
                        color: root.mutedTextColor
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                    }

                    // Tag path
                    Text {
                        width: parent.width * 0.2
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.tagId || "?"
                        color: root.textColor
                        font.pixelSize: 11
                        font.family: "Noto Sans SC"
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    // Message
                    Text {
                        width: parent.width * 0.35
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.message || ""
                        color: "#CBD5E1"
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                        elide: Text.ElideRight
                    }

                    // Acknowledge button
                    Rectangle {
                        width: 50
                        height: 22
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: modelData.acknowledged ? "#424242" : root.ackColor
                        visible: !modelData.acknowledged

                        Text {
                            anchors.centerIn: parent
                            text: "确认"
                            color: modelData.acknowledged ? "#9E9E9E" : "white"
                            font.pixelSize: 10
                            font.family: "Noto Sans SC"
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: !modelData.acknowledged
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (alarmManager && modelData.id) {
                                    alarmManager.acknowledgeAlarm(modelData.id)
                                    root.acknowledgeRequested(modelData.id)
                                }
                            }
                        }
                    }

                    // Acknowledged indicator
                    Text {
                        width: 50
                        anchors.verticalCenter: parent.verticalCenter
                        text: "已确认"
                        color: "#616161"
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                        visible: modelData.acknowledged
                        horizontalAlignment: Text.AlignHCenter
                    }
                }

                // Flashing indicator for unacknowledged emergency alarms
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 3
                    color: {
                        if (modelData.acknowledged) return "transparent"
                        var sev = modelData.severity || ""
                        if (sev === "emergency") return root.emergencyColor
                        if (sev === "critical") return root.criticalColor
                        if (sev === "warning") return root.warningColor
                        return "transparent"
                    }
                    radius: 2
                    visible: !modelData.acknowledged

                    SequentialAnimation on opacity {
                        running: !modelData.acknowledged &&
                                 (modelData.severity === "emergency" ||
                                  modelData.severity === "critical")
                        loops: Animation.Infinite
                        NumberAnimation { to: 0.3; duration: 500; easing.type: EaseInOutQuad }
                        NumberAnimation { to: 1.0; duration: 500; easing.type: EaseInOutQuad }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: parent.color = "#1A3050"
                    onExited: parent.color = index % 2 === 0 ? root.rowColor : root.rowAltColor
                }
            }
        }

        // ── Empty state ────────────────────────────────────────
        Text {
            id: emptyTextItem
            anchors.centerIn: parent
            text: root.emptyText
            color: root.mutedTextColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
            visible: !alarmManager || alarmManager.activeAlarms.length === 0
        }
    }

    // ── Helper Functions ───────────────────────────────────────

    function severityColor(severity) {
        if (severity === "emergency") return root.emergencyColor
        if (severity === "critical")  return root.criticalColor
        if (severity === "warning")   return root.warningColor
        return root.mutedTextColor
    }

    function severityBg(severity) {
        if (severity === "emergency") return "#3D0000"
        if (severity === "critical")  return "#2A1500"
        if (severity === "warning")   return "#1A2A00"
        return "#1A1A2E"
    }

    function severityLabel(severity) {
        if (severity === "emergency") return "紧急"
        if (severity === "critical")  return "危险"
        if (severity === "warning")   return "警告"
        return "信息"
    }

    function formatTimestamp(ts) {
        if (!ts || ts === 0) return "--:--"
        var d = new Date(ts * 1000)
        var hh = d.getHours().toString().padStart(2, '0')
        var mm = d.getMinutes().toString().padStart(2, '0')
        var ss = d.getSeconds().toString().padStart(2, '0')
        return hh + ":" + mm + ":" + ss
    }
}
