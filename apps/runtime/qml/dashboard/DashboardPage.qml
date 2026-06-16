pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import "../theme/HyDesignTokens.qml"

/*!
    \qmltype DashboardPage
    \brief Main real-time data-driven dashboard for the Huayan Runtime.

    Composes all dashboard components:
    - Mock/Real data toggle
    - Analog gauge panel (gas monitoring, ventilation, drainage)
    - Trend sparkline panel
    - Control button panel
    - Diagnostic panel (right sidebar)

    All components bind to the C++ MqttDataBridge registered as
    a QML context property named \c mqttBridge.
*/

Item {
    id: root

    property bool isDarkMode: true

    // ── Mock tags (used when mqttBridge.mockMode is true) ─────
    // These mirror the mock tags from MqttDataBridge.cpp
    readonly property var mockTags: [
        // GasMonitoring
        { path: "GasMonitoring/Sensor01/CH4",     label: "Methane CH4",      unit: "%LEL", value: 12.5, min: 0, max: 100, quality: 0, warnHigh: 60, alarmHigh: 80 },
        { path: "GasMonitoring/Sensor01/CO",      label: "CO",               unit: "ppm",  value: 8.2,  min: 0, max: 500, quality: 0, warnHigh: 200, alarmHigh: 400 },
        { path: "GasMonitoring/Sensor01/O2",      label: "O₂",               unit: "%",    value: 20.9, min: 0, max: 25,  quality: 0, warnHigh: 23, alarmHigh: 24.5 },
        { path: "GasMonitoring/Sensor01/H2S",     label: "H₂S",              unit: "ppm",  value: 0.3,  min: 0, max: 50,  quality: 0, warnHigh: 10, alarmHigh: 20 },
        // Ventilation
        { path: "Ventilation/MainFan01/Speed",    label: "Main Fan Speed",   unit: "RPM",  value: 1450, min: 0, max: 3000, quality: 0, warnHigh: 2500, alarmHigh: 2800 },
        { path: "Ventilation/Duct01/Flow",        label: "Duct Flow",        unit: "m³/s", value: 85.3, min: 0, max: 200, quality: 0, warnHigh: 150, alarmHigh: 180 },
        // Drainage
        { path: "Drainage/Pump01/Pressure",       label: "Pump Pressure",    unit: "bar",  value: 4.2,  min: 0, max: 10,  quality: 0, warnHigh: 8, alarmHigh: 9.5 },
        { path: "Drainage/Tank01/Level",          label: "Tank Level",       unit: "%",    value: 62.0, min: 0, max: 100, quality: 0, warnHigh: 85, alarmHigh: 95 },
        // Quality demo - Bad
        { path: "GasMonitoring/Sensor02/CH4",     label: "Sensor02 CH4",     unit: "%LEL", value: 0.0,  min: 0, max: 100, quality: 1, warnHigh: 60, alarmHigh: 80 },
        // Quality demo - Uncertain
        { path: "Ventilation/Duct02/Flow",        label: "Duct02 Flow",      unit: "m³/s", value: 45.0, min: 0, max: 200, quality: 2, warnHigh: 150, alarmHigh: 180 }
    ]

    // ── Layout ─────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        color: "#0D1B2A"

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // ── Header Bar ─────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                color: "#0A1628"
                border.width: 1
                border.color: "#1B2838"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 12

                    // Title
                    Text {
                        text: "Industrial Dashboard"
                        font.pixelSize: 16
                        font.bold: true
                        color: "#E0E0E0"
                    }

                    Item { Layout.fillWidth: true }

                    // Connection status indicator
                    Rectangle {
                        Layout.preferredWidth: connectionStatus.width + 16
                        Layout.preferredHeight: 28
                        radius: 14
                        color: mqttBridge && mqttBridge.connected ? "#1B5E20" : "#B71C1C"
                        border.width: 1
                        border.color: mqttBridge && mqttBridge.connected ? "#4CAF50" : "#F44336"

                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 6

                            Rectangle {
                                width: 8
                                height: 8
                                radius: 4
                                color: mqttBridge && mqttBridge.connected ? "#4CAF50" : "#F44336"
                            }

                            Text {
                                id: connectionStatus
                                text: mqttBridge && mqttBridge.connected
                                      ? "MQTT Connected"
                                      : "MQTT Disconnected"
                                font.pixelSize: 11
                                color: mqttBridge && mqttBridge.connected ? "#A5D6A7" : "#EF9A9A"
                            }
                        }
                    }

                    // Broker URL
                    Text {
                        text: mqttBridge ? mqttBridge.brokerUrl : ""
                        font.pixelSize: 10
                        color: "#546E7A"
                        visible: mqttBridge && mqttBridge.connected
                    }

                    // Mock/Real toggle
                    Rectangle {
                        Layout.preferredWidth: toggleRow.width + 20
                        Layout.preferredHeight: 28
                        radius: 14
                        color: mqttBridge && mqttBridge.mockMode ? "#37474F" : "#1565C0"

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (mqttBridge) {
                                    mqttBridge.mockMode = !mqttBridge.mockMode
                                }
                            }
                        }

                        RowLayout {
                            id: toggleRow
                            anchors.centerIn: parent
                            spacing: 6

                            Text {
                                text: "Mock"
                                font.pixelSize: 11
                                font.bold: mqttBridge && mqttBridge.mockMode
                                color: mqttBridge && mqttBridge.mockMode ? "#E0E0E0" : "#78909C"
                            }

                            Rectangle {
                                width: 20
                                height: 12
                                radius: 6
                                color: mqttBridge && mqttBridge.mockMode ? "#4CAF50" : "#1976D2"

                                Rectangle {
                                    width: 8
                                    height: 8
                                    radius: 4
                                    color: "white"
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: mqttBridge && mqttBridge.mockMode ? undefined : parent.left
                                    anchors.right: mqttBridge && mqttBridge.mockMode ? parent.right : undefined
                                    anchors.margins: 2
                                }
                            }

                            Text {
                                text: "Real"
                                font.pixelSize: 11
                                font.bold: mqttBridge && !mqttBridge.mockMode
                                color: mqttBridge && !mqttBridge.mockMode ? "#E0E0E0" : "#78909C"
                            }
                        }
                    }
                }
            }

            // ── Main Content ───────────────────────────────────
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 8

                // ── Left: Gauges + Trends + Controls ───────────
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 8
                    Layout.margins: 8

                    // Section: Process Gauges
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: gaugeGrid.height + 36
                        color: "#0D1B2A"
                        radius: 8
                        border.width: 1
                        border.color: "#1B2838"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 8

                            Text {
                                text: "Process Values"
                                font.pixelSize: 12
                                font.bold: true
                                color: "#90A4AE"
                                leftPadding: 4
                            }

                            GridLayout {
                                id: gaugeGrid
                                columns: 4
                                rowSpacing: 8
                                columnSpacing: 8

                                Repeater {
                                    model: mockTags

                                    delegate: HyGauge {
                                        required property var modelData
                                        required property int index

                                        value: mqttBridge
                                               ? mqttBridge.tagValue(modelData.path)
                                               : modelData.value
                                        rangeMin: modelData.min
                                        rangeMax: modelData.max
                                        unit: modelData.unit
                                        label: modelData.label
                                        tagPath: modelData.path
                                        tagQuality: mqttBridge
                                                    ? mqttBridge.tagQuality(modelData.path)
                                                    : modelData.quality
                                        alarmHigh: modelData.alarmHigh
                                        warnHigh: modelData.warnHigh
                                        Layout.preferredWidth: 150
                                        Layout.preferredHeight: 170
                                    }
                                }
                            }
                        }
                    }

                    // Section: Trend sparklines
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 120
                        color: "#0D1B2A"
                        radius: 8
                        border.width: 1
                        border.color: "#1B2838"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            Text {
                                text: "Trends"
                                font.pixelSize: 12
                                font.bold: true
                                color: "#90A4AE"
                                leftPadding: 4
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 8

                                // Trend 1: CH4
                                HyTrend {
                                    label: "CH4 Trend"
                                    unit: "%LEL"
                                    value: mqttBridge
                                           ? mqttBridge.tagValue("GasMonitoring/Sensor01/CH4")
                                           : 12.5
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("GasMonitoring/Sensor01/CH4")
                                                : 0
                                    dataPoints: []
                                    alarmHigh: 80
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 80
                                }

                                // Trend 2: Fan Speed
                                HyTrend {
                                    label: "Main Fan RPM"
                                    unit: "RPM"
                                    value: mqttBridge
                                           ? mqttBridge.tagValue("Ventilation/MainFan01/Speed")
                                           : 1450
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("Ventilation/MainFan01/Speed")
                                                : 0
                                    dataPoints: []
                                    alarmHigh: 2800
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 80
                                }

                                // Trend 3: Tank Level
                                HyTrend {
                                    label: "Tank Level"
                                    unit: "%"
                                    value: mqttBridge
                                           ? mqttBridge.tagValue("Drainage/Tank01/Level")
                                           : 62.0
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("Drainage/Tank01/Level")
                                                : 0
                                    dataPoints: []
                                    alarmHigh: 95
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 80
                                }
                            }
                        }
                    }

                    // Section: Control Buttons
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        color: "#0D1B2A"
                        radius: 8
                        border.width: 1
                        border.color: "#1B2838"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            Text {
                                text: "Controls"
                                font.pixelSize: 12
                                font.bold: true
                                color: "#90A4AE"
                                leftPadding: 4
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                HyButton {
                                    text: "Start Main Fan"
                                    buttonStyle: "start"
                                    tagPath: "Ventilation/MainFan01/Command"
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("Ventilation/MainFan01/Speed")
                                                : 0
                                    onActivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                    onDeactivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                }

                                HyButton {
                                    text: "Stop Main Fan"
                                    buttonStyle: "stop"
                                    tagPath: "Ventilation/MainFan01/Command"
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("Ventilation/MainFan01/Speed")
                                                : 0
                                    onActivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                    onDeactivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                }

                                HyButton {
                                    text: "Open Valve 01"
                                    buttonStyle: "primary"
                                    isMomentary: false
                                    tagPath: "Drainage/Valve01/Command"
                                    tagQuality: mqttBridge
                                                ? mqttBridge.tagQuality("Drainage/Tank01/Level")
                                                : 0
                                    onActivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                    onDeactivated: {
                                        if (mqttBridge) {
                                            var parts = tagPath.split('/');
                                            if (parts.length >= 3) mqttBridge.publishTag(parts[0], parts[1], parts.slice(2).join('/'), value)
                                        }
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }

                // ── Right: Diagnostic Panel ────────────────────
                DiagnosticPanel {
                    Layout.preferredWidth: 260
                    Layout.fillHeight: true
                    Layout.margins: 8
                    title: "Link Diagnostics"
                    diagnosticEntries: mqttBridge
                                       ? mqttBridge.diagnostics
                                       : [
                                           { name: "MQTT Broker", type: "mqtt", status: 0, lastHeartbeat: "", messageCount: 0 },
                                           { name: "Modbus Gateway", type: "modbus", status: 0, lastHeartbeat: "", messageCount: 0 },
                                           { name: "OPC UA Gateway", type: "opcua", status: 0, lastHeartbeat: "", messageCount: 0 }
                                       ]
                }
            }
        }
    }
}
