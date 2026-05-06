Rectangle {
    id: root

    color: "#0d1117"

    RowLayout {
        anchors.fill: parent

        IndustrialNavRail {
            id: navRail
            Layout.preferredWidth: 64
            Layout.fillHeight: true

            Component.onCompleted: {
                navRail.addNavItem("cards", "🃏", "Cards")
                navRail.addNavItem("badges", "🏷️", "Badges")
                navRail.addNavItem("alarms", "⚠️", "Alarms")
                navRail.addNavItem("tags", "🏷️", "Tags")
                navRail.addNavItem("flow", "➡️", "Flow")
                navRail.addNavItem("toolbar", "🔧", "Toolbar")
            }
        }

        Rectangle {
            id: contentArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#161b22"

            StackLayout {
                anchors.fill: parent
                currentIndex: currentPage

                ColumnLayout {
                    id: cardsPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "IndustrialCard Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        IndustrialCard {
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: 120
                            title: "Production Line A"
                            subtitle: "Status: Operational"
                            elevated: true
                        }

                        IndustrialCard {
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: 120
                            title: "Production Line B"
                            subtitle: "Status: Maintenance"
                            state: "warning"
                        }

                        IndustrialCard {
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: 120
                            title: "Production Line C"
                            subtitle: "Status: Error"
                            state: "error"
                        }

                        IndustrialCard {
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: 120
                            title: "Production Line D"
                            subtitle: "Status: Offline"
                            state: "disabled"
                        }
                    }
                }

                ColumnLayout {
                    id: badgesPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "StatusBadge Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        StatusBadge {
                            status: "active"
                            text: "RUNNING"
                        }

                        StatusBadge {
                            status: "warning"
                            text: "WARNING"
                        }

                        StatusBadge {
                            status: "error"
                            text: "ALARM"
                        }

                        StatusBadge {
                            status: "disabled"
                            text: "STOPPED"
                        }

                        StatusBadge {
                            status: "normal"
                            text: "IDLE"
                        }
                    }
                }

                ColumnLayout {
                    id: alarmsPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "AlarmBanner Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    AlarmBanner {
                        Layout.fillWidth: true
                        level: "error"
                        message: "Critical: Temperature exceeds safe limits"
                        timestamp: "2024-01-15 14:32:18"
                    }

                    AlarmBanner {
                        Layout.fillWidth: true
                        level: "warning"
                        message: "Warning: Pressure approaching threshold"
                        timestamp: "2024-01-15 14:30:05"
                    }

                    AlarmBanner {
                        Layout.fillWidth: true
                        level: "info"
                        message: "Info: Scheduled maintenance starting in 1 hour"
                        timestamp: "2024-01-15 14:00:00"
                    }
                }

                ColumnLayout {
                    id: tagsPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "TagValueCard Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        TagValueCard {
                            tagName: "temperature"
                            value: "23.5"
                            unit: "°C"
                            status: "active"
                            label: "Room Temperature"
                        }

                        TagValueCard {
                            tagName: "pressure"
                            value: "101.3"
                            unit: "kPa"
                            status: "active"
                            label: "Atmospheric Pressure"
                        }

                        TagValueCard {
                            tagName: "humidity"
                            value: "67.2"
                            unit: "%"
                            status: "warning"
                            label: "Relative Humidity"
                        }

                        TagValueCard {
                            tagName: "flow_rate"
                            value: "12.8"
                            unit: "L/min"
                            status: "error"
                            label: "Flow Rate"
                        }

                        TagValueCard {
                            tagName: "power"
                            value: "0"
                            unit: "kW"
                            status: "disabled"
                            label: "Power Output"
                        }
                    }
                }

                ColumnLayout {
                    id: flowPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "DataFlowLine Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        color: "#1a202c"
                        radius: 8
                        border.width: 1
                        border.color: "#2d3748"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            DataFlowLine {
                                Layout.fillWidth: true
                                source: "temperature"
                                target: "display.text"
                                status: "active"
                                value: "23.5"
                                unit: "°C"
                            }

                            DataFlowLine {
                                Layout.fillWidth: true
                                source: "motor_status"
                                target: "indicator.visible"
                                status: "active"
                                value: "1"
                            }

                            DataFlowLine {
                                Layout.fillWidth: true
                                source: "valve_position"
                                target: "gauge.value"
                                status: "warning"
                                value: "87.5"
                                unit: "%"
                            }

                            DataFlowLine {
                                Layout.fillWidth: true
                                source: "sensor_data"
                                target: "database.write"
                                status: "disabled"
                            }
                        }
                    }
                }

                ColumnLayout {
                    id: toolbarPage
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Text {
                        text: "IndustrialToolbar Components"
                        color: "#e6edf3"
                        font.pixelSize: 24
                        font.family: "Segoe UI"
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    IndustrialToolbar {
                        Layout.fillWidth: true
                        title: "Industrial Designer"
                        subtitle: "v1.1.0"
                    }

                    IndustrialToolbar {
                        Layout.fillWidth: true
                        title: "Production Monitoring"
                        subtitle: "Line A - Shift 1"
                    }
                }
            }
        }
    }

    property int currentPage: 0

    Connections {
        target: navRail
        function onNavigated(id) {
            switch(id) {
                case "cards": currentPage = 0; break
                case "badges": currentPage = 1; break
                case "alarms": currentPage = 2; break
                case "tags": currentPage = 3; break
                case "flow": currentPage = 4; break
                case "toolbar": currentPage = 5; break
            }
        }
    }
}