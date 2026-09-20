pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../theme"

/*!
    \qmltype AlarmNotificationBar
    \brief Floating notification bar for incoming alarms with slide-in animation.

    Displays new alarms as they arrive with severity-colored indicators,
    auto-hides after a configurable timeout, and queues multiple notifications.

    Connects to the C++ IAlarmService context property named \c alarmService
    and listens for \c alarmTriggered signals.
*/

import "../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Reference to the IAlarmService context property
    property var alarmService: null

    /// Notification display duration in milliseconds
    property int displayDurationMs: 5000

    /// Maximum number of queued notifications
    property int maxQueueLength: 5

    /// Slide-in animation duration
    property int slideDurationMs: 300

    /// Colors
    property color bgColor: tokens.colorBgBase
    property color borderColor: tokens.colorBorder
    property color textColor: tokens.colorTextPrimary
    property color mutedTextColor: tokens.colorTextSecondary
    property color emergencyColor: tokens.pageDanger
    property color criticalColor: tokens.pageDanger
    property color warningColor: tokens.colorWarning

    // ── Internal State ─────────────────────────────────────────

    /// Queue of pending notifications
    property var notificationQueue: []

    /// Currently displayed notification data
    property var currentNotification: null

    /// Timer for auto-hiding current notification
    property var hideTimer: Timer {
        id: hideTimer
        interval: root.displayDurationMs
        onTriggered: root.dismissCurrent()
    }

    /// Timer to process the next notification in queue
    property var queueTimer: Timer {
        id: queueTimer
        interval: 300
        onTriggered: root.showNext()
    }

    // ── Visual ─────────────────────────────────────────────────

    // Position at top-right corner of parent
    anchors.top: parent.top
    anchors.right: parent.right
    anchors.margins: 16

    width: 360
    height: currentNotification ? notifContent.height + 24 : 0
    radius: 8
    color: bgColor
    border.width: 1
    border.color: borderColor

    visible: currentNotification !== null
    opacity: currentNotification ? 1.0 : 0.0
    z: 9999

    // Slide-in from right
    transform: Translate {
        id: slideTransform
        x: root.currentNotification ? 0 : 400
    }

    Behavior on opacity {
        NumberAnimation { duration: root.slideDurationMs; easing.type: Easing.OutCubic }
    }

    Behavior on height {
        NumberAnimation { duration: 200; easing.type: Easing.OutQuad }
    }

    Behavior on slideTransform.x {
        NumberAnimation { duration: root.slideDurationMs; easing.type: Easing.OutCubic }
    }

    // ── Notification Content ───────────────────────────────────

    Column {
        id: notifContent
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 8

        // Severity bar + header
        Row {
            width: parent.width
            spacing: 8

            // Severity left indicator bar
            Rectangle {
                width: 4
                height: 40
                radius: 2
                anchors.verticalCenter: parent.verticalCenter
                color: severityColor(
                    root.currentNotification ? root.currentNotification.severity : "warning")
            }

            Column {
                width: parent.width - 20
                spacing: 4

                // Title row with severity label
                Row {
                    width: parent.width
                    spacing: 8

                    Text {
                        text: severityLabel(
                            root.currentNotification ? root.currentNotification.severity : "")
                        color: severityColor(
                            root.currentNotification ? root.currentNotification.severity : "warning")
                        font.pixelSize: 13
                        font.bold: true
                        font.family: "Noto Sans SC"
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: root.currentNotification ? root.currentNotification.tagId || "" : ""
                        color: root.textColor
                        font.pixelSize: 13
                        font.family: "Noto Sans SC"
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        width: parent.width - 120
                    }

                    // Close button
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "✕"
                        color: root.mutedTextColor
                        font.pixelSize: 14

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.dismissCurrent()
                        }
                    }
                }

                // Message
                Text {
                    width: parent.width
                    text: root.currentNotification ? root.currentNotification.message || "" : ""
                    color: tokens.colorTextPrimary
                    font.pixelSize: 11
                    font.family: "Noto Sans SC"
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }

                // Timestamp
                Text {
                    text: {
                        if (!root.currentNotification) return ""
                        var ts = root.currentNotification.timestamp || 0
                        return formatTimestamp(ts)
                    }
                    color: root.mutedTextColor
                    font.pixelSize: 9
                    font.family: "Noto Sans SC"
                }
            }
        }
    }

    // ── Queue Count Badge ──────────────────────────────────────

    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: -6
        anchors.rightMargin: -6
        width: badgeText.width + 10
        height: 18
        radius: 9
        color: root.emergencyColor
        visible: root.notificationQueue.length > 0

        Text {
            id: badgeText
            anchors.centerIn: parent
            text: "+" + root.notificationQueue.length
            color: "white"
            font.pixelSize: 9
            font.bold: true
        }
    }

    // ── Public Methods ─────────────────────────────────────────

    /// Push a new alarm notification into the queue
    function pushNotification(alarmData) {
        if (!alarmData) return

        // Add to queue, trim to max length
        notificationQueue.push(alarmData)
        if (notificationQueue.length > root.maxQueueLength) {
            notificationQueue.shift()
        }

        // If nothing is showing, show immediately
        if (root.currentNotification === null) {
            showNext()
        }
    }

    /// Show the next notification from queue
    function showNext() {
        if (notificationQueue.length === 0) {
            root.currentNotification = null
            return
        }

        root.currentNotification = notificationQueue.shift()
        hideTimer.restart()
    }

    /// Dismiss the current notification and show next
    function dismissCurrent() {
        hideTimer.stop()
        root.currentNotification = null
        queueTimer.restart()
    }

    /// Clear all pending notifications
    function clearAll() {
        notificationQueue = []
        root.currentNotification = null
        hideTimer.stop()
        queueTimer.stop()
    }

    // ── IAlarmService Connection ───────────────────────────────

    onAlarmServiceChanged: {
        if (root.alarmService) {
            // Connect to alarmTriggered signal from IAlarmService
            root.alarmService.alarmTriggered.connect(root.onAlarmTriggered)
            console.log("AlarmNotificationBar: connected to alarmService")
        }
    }

    function onAlarmTriggered(eventData) {
        // Parse the AlarmEvent data from IAlarmService
        var alarmInfo = {
            id: eventData.id || "",
            tagId: eventData.tagName || "",
            severity: mapPriorityToSeverity(eventData.priority || "medium"),
            message: eventData.message || "",
            timestamp: eventData.triggeredAt ? eventData.triggeredAt.getTime() / 1000 : Math.floor(Date.now() / 1000)
        }
        root.pushNotification(alarmInfo)
    }

    /// Map IAlarmService priority strings to severity levels
    function mapPriorityToSeverity(priority) {
        if (priority === "critical") return "critical"
        if (priority === "high")     return "warning"
        if (priority === "medium")   return "warning"
        return "info"
    }

    // ── Helper Functions ───────────────────────────────────────

    function severityColor(severity) {
        if (severity === "emergency") return root.emergencyColor
        if (severity === "critical")  return root.criticalColor
        if (severity === "warning")   return root.warningColor
        return root.mutedTextColor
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
