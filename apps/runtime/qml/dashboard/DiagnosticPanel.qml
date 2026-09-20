pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme" as Theme
/*!
    \qmltype DiagnosticPanel
    \brief Device link health status panel for the real-time dashboard.

    Shows each data source (MQTT broker, Modbus gateway, OPC UA gateway)
    with connection status indicator, message count, and last heartbeat.
    Updates in real time from MqttDataBridge.
*/

Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Array of diagnostic entries from MqttDataBridge
    /// Each entry: {name, type, status, lastHeartbeat, messageCount}
    property var diagnosticEntries: []

    /// Panel title
    property string title: "Link Diagnostics"

    implicitWidth: 280
    implicitHeight: 200

    // ── Status colors ──────────────────────────────────────────
    readonly property color statusConnected:    tokens.colorSuccess
    readonly property color statusConnecting:   tokens.pageWarningAmber
    readonly property color statusDisconnected: tokens.pageDanger
    readonly property color statusError:        tokens.pageDanger

    readonly property var __statusColors: [
        statusDisconnected,  // 0: Disconnected
        statusConnecting,    // 1: Connecting
        statusConnected,     // 2: Connected
        statusError          // 3: Error
    ]

    readonly property var __statusLabels: [
        "Disconnected",      // 0
        "Connecting...",     // 1
        "Connected",         // 2
        "Error"              // 3
    ]

    readonly property var __typeIcons: [
        "M",  // mqtt
        "B",  // modbus
        "O"   // opcua
    ]

    readonly property var __typeColors: [
        tokens.chartSeries5,  // mqtt - cyan
        tokens.pageWarningSoft,  // modbus - orange
        tokens.chartSeries6   // opcua - purple
    ]

    // ── Visual ─────────────────────────────────────────────────
    color: tokens.colorBgBase
    radius: 8
    border.width: 1
    border.color: tokens.pageSurfaceRaised

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // ── Header ─────────────────────────────────────────────
        Text {
            text: root.title
            font.pixelSize: 13
            font.bold: true
            color: tokens.colorTextPrimary
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: tokens.pageSurfaceRaised
        }

        // ── Diagnostic entries ─────────────────────────────────
        ListView {
            id: diagListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6
            clip: true

            model: root.diagnosticEntries

            delegate: Item {
                required property var modelData
                required property int index

                width: ListView.view.width
                height: 44

                Rectangle {
                    anchors.fill: parent
                    radius: 6
                    color: tokens.pageSurfaceRaised
                    border.width: 1
                    border.color: tokens.pageSurfaceRaised

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 8

                        // Type badge
                        Rectangle {
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                            radius: 12
                            color: {
                                var type = modelData.type || "mqtt"
                                if (type === "mqtt")  return tokens.chartSeries5
                                if (type === "modbus") return tokens.pageWarningSoft
                                if (type === "opcua")  return tokens.chartSeries6
                                return tokens.pageTextMuted
                            }

                            Text {
                                anchors.centerIn: parent
                                text: {
                                    var type = modelData.type || "mqtt"
                                    if (type === "mqtt")  return "M"
                                    if (type === "modbus") return "B"
                                    if (type === "opcua")  return "O"
                                    return "?"
                                }
                                font.pixelSize: 11
                                font.bold: true
                                color: "white"
                            }
                        }

                        // Name and heartbeat
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Text {
                                text: modelData.name || "Unknown"
                                font.pixelSize: 12
                                font.bold: true
                                color: tokens.colorTextPrimary
                                elide: Text.ElideRight
                            }

                            Text {
                                text: modelData.lastHeartbeat
                                      ? "Heartbeat: " + modelData.lastHeartbeat
                                      : "No heartbeat"
                                font.pixelSize: 10
                                color: tokens.pageTextMuted
                            }
                        }

                        // Message count
                        Text {
                            text: modelData.messageCount !== undefined
                                  ? modelData.messageCount + " msg"
                                  : "—"
                            font.pixelSize: 10
                            color: tokens.pageTextDim
                            Layout.alignment: Qt.AlignVCenter
                        }

                        // Status indicator
                        Rectangle {
                            Layout.preferredWidth: 10
                            Layout.preferredHeight: 10
                            radius: 5
                            color: {
                                var s = modelData.status !== undefined ? modelData.status : 0
                                if (s >= 0 && s < root.__statusColors.length)
                                    return root.__statusColors[s]
                                return root.statusDisconnected
                            }

                            Behavior on color {
                                ColorAnimation { duration: 300 }
                            }

                            // Pulsing animation for connecting
                            SequentialAnimation on opacity {
                                running: (modelData.status !== undefined ? modelData.status : 0) === 1
                                loops: Animation.Infinite
                                NumberAnimation { from: 1.0; to: 0.3; duration: 600 }
                                NumberAnimation { from: 0.3; to: 1.0; duration: 600 }
                            }
                        }

                        // Status text
                        Text {
                            text: {
                                var s = modelData.status !== undefined ? modelData.status : 0
                                if (s >= 0 && s < root.__statusLabels.length)
                                    return root.__statusLabels[s]
                                return "Unknown"
                            }
                            font.pixelSize: 10
                            color: {
                                var s = modelData.status !== undefined ? modelData.status : 0
                                if (s >= 0 && s < root.__statusColors.length)
                                    return root.__statusColors[s]
                                return tokens.pageDanger
                            }
                        }
                    }
                }
            }

            // Empty state
            Text {
                anchors.centerIn: parent
                visible: diagListView.count === 0
                text: "No data sources detected"
                font.pixelSize: 12
                color: tokens.pageTextDim
            }
        }
    }
}
