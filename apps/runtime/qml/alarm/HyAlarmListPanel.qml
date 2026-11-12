pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "../theme" as Theme
/*!
    \qmltype HyAlarmListPanel
    \brief Alarm list display panel for the Huayan Runtime dashboard.

    Shows active alarms with time, severity level, tag source, and description.
    Supports acknowledge button, auto-refresh via binding to alarmService.

    Connects to the C++ IAlarmService context property named \c alarmService.
*/

Rectangle {
    property var tokens: Theme.HyDesignTokens
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Panel title
    property string title: "告警列表"

    /// Placeholder text when no alarms
    property string emptyText: "暂无活动告警"

    /// Maximum visible alarm entries (0 = no limit)
    property int maxVisible: 0

    /// Reference to the IAlarmService context property
    property var alarmService: null

    /// Background colors
    property color panelColor: tokens.colorBgBase
    property color borderColor: tokens.pageSurfaceRaised
    property color headerColor: tokens.pageSurfaceDeep
    property color rowColor: tokens.pageSurfaceRaised
    property color rowAltColor: tokens.pageSurfaceRaised
    property color textColor: tokens.colorTextPrimary
    property color mutedTextColor: tokens.pageTextMuted
    property color ackColor: tokens.colorSuccess
    property color criticalColor: tokens.pageDanger
    property color warningColor: tokens.colorWarning
    property color emergencyColor: tokens.pageDanger

    // ── Signals ────────────────────────────────────────────────

    /// Emitted when user clicks acknowledge on an alarm
    signal acknowledgeRequested(string eventId)

    /// Emitted when user clicks acknowledge all
    signal acknowledgeAllRequested()

    // ── Helper Functions ───────────────────────────────────────

    /// Compute unacknowledged count from active alarms
    function unacknowledgedCount() {
        if (!alarmService) return 0
        var alarms = alarmService.activeAlarms()
        var count = 0
        for (var i = 0; i < alarms.length; i++) {
            if (alarms[i].state !== 2) count++  // 2 = Acknowledged
        }
        return count
    }

    /// Map IAlarmService priority string to severity
    function mapSeverity(priority) {
        if (priority === "critical") return "critical"
        if (priority === "high")     return "warning"
        if (priority === "medium")   return "warning"
        return "info"
    }

    /// Map state enum to acknowledged boolean
    function isAcknowledged(state) {
        return state === 2  // AlarmState::Acknowledged
    }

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

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8

                // Title bar
                Rectangle {
                    Layout.preferredWidth: 4
                    Layout.preferredHeight: 18
                    radius: 2
                    color: root.criticalColor
                    Layout.alignment: Qt.AlignVCenter
                }

                Text {
                    text: root.title
                    color: root.textColor
                    font.pixelSize: 14
                    font.bold: true
                    font.family: "Noto Sans SC"
                    Layout.alignment: Qt.AlignVCenter
                }

                // Unacknowledged count badge
                Rectangle {
                    visible: root.unacknowledgedCount() > 0
                    Layout.preferredWidth: badgeText.width + 12
                    Layout.preferredHeight: 20
                    radius: 10
                    color: root.criticalColor
                    Layout.alignment: Qt.AlignVCenter

                    Text {
                        id: badgeText
                        anchors.centerIn: parent
                        text: root.unacknowledgedCount()
                        color: "white"
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                Item { Layout.preferredWidth: 1; Layout.preferredHeight: 1; Layout.fillWidth: true }

                // Acknowledge all button
                Rectangle {
                    id: ackAllBtn
                    Layout.preferredWidth: ackAllText.width + 16
                    Layout.preferredHeight: 24
                    radius: 4
                    color: tokens.shadowColorBase
                    visible: root.unacknowledgedCount() > 0
                    Layout.alignment: Qt.AlignVCenter

                    Text {
                        id: ackAllText
                        anchors.centerIn: parent
                        text: "全部确认"
                        color: tokens.pageSuccessSoft
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (alarmService) {
                                var alarms = alarmService.activeAlarms()
                                for (var i = 0; i < alarms.length; i++) {
                                    if (alarms[i].state !== 2)
                                        alarmService.acknowledgeAlarm(alarms[i].id)
                                }
                                root.acknowledgeAllRequested()
                            }
                        }
                    }
                }

                // Refresh button
                Rectangle {
                    id: refreshBtn
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    radius: 4
                    color: tokens.pageSurfaceRaised
                    Layout.alignment: Qt.AlignVCenter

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
                            // Trigger re-evaluation of active alarms
                            if (alarmService) {
                                alarmListView.model = alarmService.activeAlarms()
                            }
                        }
                    }
                }
            }
        }

        // ── Column headers ─────────────────────────────────────
        Rectangle {
            id: headerRow
            width: parent.width
            height: 28
            radius: 4
            color: tokens.pageSurfaceRaised
            visible: alarmService && alarmService.activeAlarms().length > 0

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
                if (!alarmService) return []
                var alerts = alarmService.activeAlarms()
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
                    if (!isAcknowledged(modelData.state)) {
                        var sev = mapSeverity(modelData.priority || "")
                        if (sev === "emergency") return tokens.pageSurfaceAlarmDeep
                        if (sev === "critical") return tokens.pageSurfaceWarnDeep
                        return index % 2 === 0 ? root.rowColor : root.rowAltColor
                    }
                    return index % 2 === 0 ? root.rowColor : root.rowAltColor
                }

            RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 8

                    // Severity indicator
                    Rectangle {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 22
                        radius: 4
                        Layout.alignment: Qt.AlignVCenter
                        color: severityBg(mapSeverity(modelData.priority || "warning"))
                        border.width: 1
                        border.color: severityColor(mapSeverity(modelData.priority || "warning"))

                        Text {
                            anchors.centerIn: parent
                            text: severityLabel(mapSeverity(modelData.priority || "warning"))
                            color: severityColor(mapSeverity(modelData.priority || "warning"))
                            font.pixelSize: 10
                            font.family: "Noto Sans SC"
                            font.bold: true
                        }
                    }

                    // Timestamp
                    Text {
                        Layout.preferredWidth: 56
                        Layout.alignment: Qt.AlignVCenter
                        text: formatAlarmTime(modelData.triggeredAt)
                        color: root.mutedTextColor
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                    }

                    // Tag path
                    Text {
                        Layout.preferredWidth: parent.width * 0.2
                        Layout.alignment: Qt.AlignVCenter
                        text: modelData.tagName || "?"
                        color: root.textColor
                        font.pixelSize: 11
                        font.family: "Noto Sans SC"
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    // Message
                    Text {
                        Layout.preferredWidth: parent.width * 0.35
                        Layout.alignment: Qt.AlignVCenter
                        text: modelData.message || ""
                        color: tokens.colorTextPrimary
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                        elide: Text.ElideRight
                    }

                    // Acknowledge button
                    Rectangle {
                        Layout.preferredWidth: 50
                        Layout.preferredHeight: 22
                        radius: 4
                        Layout.alignment: Qt.AlignVCenter
                        color: isAcknowledged(modelData.state) ? tokens.colorBorder : root.ackColor
                        visible: !isAcknowledged(modelData.state)

                        Text {
                            anchors.centerIn: parent
                            text: "确认"
                            color: isAcknowledged(modelData.state) ? tokens.colorTextSecondary : "white"
                            font.pixelSize: 10
                            font.family: "Noto Sans SC"
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: !isAcknowledged(modelData.state)
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (alarmService && modelData.id) {
                                    alarmService.acknowledgeAlarm(modelData.id)
                                    root.acknowledgeRequested(modelData.id)
                                }
                            }
                        }
                    }

                    // Acknowledged indicator
                    Text {
                        Layout.preferredWidth: 50
                        Layout.alignment: Qt.AlignVCenter
                        text: "已确认"
                        color: tokens.pageTextNeutral
                        font.pixelSize: 10
                        font.family: "Noto Sans SC"
                        visible: isAcknowledged(modelData.state)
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
                        if (isAcknowledged(modelData.state)) return "transparent"
                        var sev = mapSeverity(modelData.priority || "")
                        if (sev === "emergency") return root.emergencyColor
                        if (sev === "critical") return root.criticalColor
                        if (sev === "warning") return root.warningColor
                        return "transparent"
                    }
                    radius: 2
                    visible: !isAcknowledged(modelData.state)

                    SequentialAnimation on opacity {
                        running: !isAcknowledged(modelData.state) &&
                                 (mapSeverity(modelData.priority || "") === "emergency" ||
                                  mapSeverity(modelData.priority || "") === "critical")
                        loops: Animation.Infinite
                        NumberAnimation { to: 0.3; duration: 500; easing.type: EaseInOutQuad }
                        NumberAnimation { to: 1.0; duration: 500; easing.type: EaseInOutQuad }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: parent.color = tokens.colorBorderSoft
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
            visible: !alarmService || alarmService.activeAlarms().length === 0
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
        if (severity === "emergency") return tokens.pageSurfaceAlarmDeep
        if (severity === "critical")  return tokens.pageSurfaceWarnDeep
        if (severity === "warning")   return tokens.pageSurfaceDeep
        return tokens.colorBgBase
    }

    function severityLabel(severity) {
        if (severity === "emergency") return "紧急"
        if (severity === "critical")  return "危险"
        if (severity === "warning")   return "警告"
        return "信息"
    }

    function formatAlarmTime(qdatetime) {
        if (!qdatetime) return "--:--"
        var d = new Date(qdatetime.getTime())
        var hh = d.getHours().toString().padStart(2, '0')
        var mm = d.getMinutes().toString().padStart(2, '0')
        var ss = d.getSeconds().toString().padStart(2, '0')
        return hh + ":" + mm + ":" + ss
    }
}
