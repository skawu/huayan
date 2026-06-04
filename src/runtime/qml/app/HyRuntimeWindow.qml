import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15
import QtQuick.Dialogs 1.3

import "qrc:/runtime/qml/components"
import "qrc:/runtime/qml/pages"

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 800
    title: "Huayan V1.0 - SCADA Runtime"

    // ── Top Status Bar (Rockwell FactoryTalk style) ──
    Rectangle {
        height: 40
        color: ThemeTokens.colorBgPanel
        border.color: ThemeTokens.colorBorder
        border.width: ThemeTokens.borderThin

        RowLayout {
            anchors.fill: parent
            spacing: ThemeTokens.spaceSm

            // System time
            Label {
                text: "Time: " + Qt.formatTime(new Date(), "hh:mm:ss")
                color: ThemeTokens.colorTextPrimary
                font.pixelSize: ThemeTokens.fontBody
            }

            // Connection status
            Item {
                Layout.fillWidth: true
                Label {
                    text: "System Status: CONNECTED"
                    color: ThemeTokens.colorSuccess
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: ThemeTokens.fontBody
                }
            }

            // Current page
            Label {
                text: "Current Page: " + currentPage
                color: ThemeTokens.colorTextPrimary
                font.pixelSize: ThemeTokens.fontBody
            }
        }
    }

    // ── Main Content Area (Rockwell FactoryTalk layout) ──
    RowLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 40
        spacing: ThemeTokens.spaceSm

        // ── Left: Process Navigation Tree ──
        Rectangle {
            Layout.preferredWidth: 250
            Layout.minimumWidth: 200
            Layout.fillHeight: true
            color: ThemeTokens.colorBgSurface
            border.color: ThemeTokens.colorBorder
            border.width: ThemeTokens.borderThin

            ColumnLayout {
                anchors.fill: parent
                spacing: ThemeTokens.spaceSm

                // Navigation header
                Label {
                    text: "Process Navigation"
                    color: ThemeTokens.colorTextPrimary
                    font.pixelSize: ThemeTokens.fontLg
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: ThemeTokens.spaceMd
                }

                // Navigation tree
                TreeView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: processTreeModel
                    delegate: ItemDelegate {
                        contentHeight: 30
                        Rectangle {
                            anchors.fill: parent
                            color: styleData.selected ? ThemeTokens.colorBgPanel : ThemeTokens.colorBgSurface
                            border.color: ThemeTokens.colorBorder
                            border.width: ThemeTokens.borderThin
                            radius: ThemeTokens.radiusSm
                            Text {
                                text: model.display
                                color: ThemeTokens.colorTextPrimary
                                anchors.centerIn: parent
                                font.pixelSize: ThemeTokens.fontBody
                            }
                        }
                    }
                }
            }
        }

        // ── Center: Process Mimic ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: ThemeTokens.colorBgBase
            border.color: ThemeTokens.colorBorder
            border.width: ThemeTokens.borderThin

            // Process mimic content
            HyProcessMimic {
                anchors.fill: parent
                model: processModel
            }
        }

        // ── Right: Alarm Summary ──
        Rectangle {
            Layout.preferredWidth: 300
            Layout.minimumWidth: 250
            Layout.fillHeight: true
            color: ThemeTokens.colorBgSurface
            border.color: ThemeTokens.colorBorder
            border.width: ThemeTokens.borderThin

            ColumnLayout {
                anchors.fill: parent
                spacing: ThemeTokens.spaceSm

                // Alarm header
                Label {
                    text: "Alarm Summary"
                    color: ThemeTokens.colorTextPrimary
                    font.pixelSize: ThemeTokens.fontLg
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: ThemeTokens.spaceMd
                }

                // Alarm table
                HyAlarmTable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: alarmModel
                }
            }
        }
    }

    // ── Bottom Status Bar ──
    Rectangle {
        height: 30
        color: ThemeTokens.colorBgPanel
        border.color: ThemeTokens.colorBorder
        border.width: ThemeTokens.borderThin
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right

        RowLayout {
            anchors.fill: parent
            spacing: ThemeTokens.spaceSm

            Label {
                text: "Data Update: " + lastDataUpdate
                color: ThemeTokens.colorTextPrimary
                font.pixelSize: ThemeTokens.fontBody
            }

            Item {
                Layout.fillWidth: true
                Label {
                    text: "System Health: " + systemHealth
                    color: ThemeTokens.colorSuccess
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: ThemeTokens.fontBody
                }
            }

            Label {
                text: "Operation: " + currentOperation
                color: ThemeTokens.colorTextPrimary
                font.pixelSize: ThemeTokens.fontBody
            }
        }
    }

    // ── State Management ──
    property string currentPage: "Overview"
    property string lastDataUpdate: "10:30:45"
    property string systemHealth: "NORMAL"
    property string currentOperation: "STANDBY"

    // ── Models ──
    property var processTreeModel: [
        {id: "1", name: "Gas Monitoring", children: [
            {id: "1.1", name: "Sensors"},
            {id: "1.2", name: "Valves"},
            {id: "1.3", name: "Pumps"}
        ]},
        {id: "2", name: "Ventilation", children: [
            {id: "2.1", name: "Fans"},
            {id: "2.2", name: "Ducts"}
        ]},
        {id: "3", name: "Drainage", children: [
            {id: "3.1", name: "Pumps"},
            {id: "3.2", name: "Tanks"}
        ]}
    ]

    property var processModel: {
        "pages": [
            {
                "id": "overview",
                "name": "Overview",
                "items": [
                    { "type": "gas-monitoring", "x": 100, "y": 100, "width": 300, "height": 200 },
                    { "type": "ventilation", "x": 500, "y": 100, "width": 300, "height": 200 },
                    { "type": "drainage", "x": 100, "y": 400, "width": 300, "height": 200 }
                ]
            }
        ]
    }

    property var alarmModel: [
        { "type": "gas", "device": "Valve 1", "status": "CRITICAL", "value": "0.85", "unit": "ppm" },
        { "type": "temperature", "device": "Pump 2", "status": "WARNING", "value": "95", "unit": "°C" },
        { "type": "pressure", "device": "Tank 3", "status": "NORMAL", "value": "1.2", "unit": "bar" }
    ]
}