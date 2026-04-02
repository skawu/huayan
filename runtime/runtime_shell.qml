import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: runtimeWindow
    width: 1280
    height: 800
    visible: true
    title: "Huayan SCADA Runtime"
    color: "#101820"

    property bool connected: false
    property string systemStatus: connected ? "Running" : "Connecting"

    Timer {
        interval: 1500
        running: true
        repeat: false
        onTriggered: connected = true
    }

    header: ToolBar {
        padding: 10
        background: Rectangle {
            color: "#152534"
        }

        RowLayout {
            anchors.fill: parent

            Label {
                text: "Huayan Runtime"
                color: "white"
                font.pixelSize: 20
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                radius: 999
                color: connected ? "#0f5132" : "#5c3b00"
                border.width: 1
                border.color: connected ? "#198754" : "#c78b00"
                implicitWidth: 120
                implicitHeight: 30

                Text {
                    anchors.centerIn: parent
                    text: systemStatus
                    color: "white"
                    font.pixelSize: 13
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 18

        Rectangle {
            Layout.preferredWidth: 260
            Layout.fillHeight: true
            radius: 18
            color: "#172635"
            border.width: 1
            border.color: "#26394d"

            Column {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 14

                Text {
                    text: "Plant Overview"
                    color: "white"
                    font.pixelSize: 20
                    font.bold: true
                }

                Repeater {
                    model: [
                        { name: "Blast Furnace", value: "Online" },
                        { name: "Cooling Loop", value: "Stable" },
                        { name: "Power Feed", value: "Nominal" },
                        { name: "Alarm Queue", value: "2 active" }
                    ]

                    delegate: Rectangle {
                        required property var modelData
                        width: parent.width
                        height: 72
                        radius: 14
                        color: "#0f1c29"
                        border.width: 1
                        border.color: "#213345"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6

                            Text {
                                text: modelData.name
                                color: "#dfe7ef"
                                font.pixelSize: 14
                                font.bold: true
                            }

                            Text {
                                text: modelData.value
                                color: "#7dd3a7"
                                font.pixelSize: 12
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 22
            color: "#e9eef3"
            border.width: 1
            border.color: "#cad5df"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 14

                Label {
                    text: "Runtime Dashboard"
                    font.pixelSize: 22
                    font.bold: true
                    color: "#102030"
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    rowSpacing: 12
                    columnSpacing: 12

                    Repeater {
                        model: [
                            { label: "Temperature", value: "742 C", tone: "#f97316" },
                            { label: "Pressure", value: "10.5 MPa", tone: "#0ea5e9" },
                            { label: "Flow", value: "458 m3/h", tone: "#22c55e" }
                        ]

                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 150
                            radius: 16
                            color: "white"
                            border.width: 1
                            border.color: "#d7dee7"

                            Column {
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 10

                                Rectangle {
                                    width: 48
                                    height: 8
                                    radius: 4
                                    color: modelData.tone
                                }

                                Text {
                                    text: modelData.label
                                    color: "#44525f"
                                    font.pixelSize: 14
                                }

                                Text {
                                    text: modelData.value
                                    color: "#101820"
                                    font.pixelSize: 28
                                    font.bold: true
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 18
                    color: "#0d1722"
                    border.width: 1
                    border.color: "#1e3144"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true

                            ColumnLayout {
                                spacing: 2

                                Label {
                                    text: runtimeScene.currentPageTitle
                                    color: "#e7edf3"
                                    font.pixelSize: 18
                                    font.bold: true
                                }

                                Label {
                                    text: "Widgets: " + runtimeScene.widgetCount
                                    color: "#8da6bb"
                                    font.pixelSize: 12
                                }
                            }

                            Item { Layout.fillWidth: true }

                            Rectangle {
                                radius: 999
                                color: projectDocument && projectDocument.pages && projectDocument.pages.length > 0 ? "#173a2f" : "#3f2a15"
                                border.width: 1
                                border.color: projectDocument && projectDocument.pages && projectDocument.pages.length > 0 ? "#2f7d63" : "#91652e"
                                implicitWidth: 132
                                implicitHeight: 28

                                Text {
                                    anchors.centerIn: parent
                                    text: projectDocument && projectDocument.pages && projectDocument.pages.length > 0 ? "Project Loaded" : "Using Shell"
                                    color: "white"
                                    font.pixelSize: 12
                                }
                            }
                        }

                        RuntimeProjectScene {
                            id: runtimeScene
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            projectDocument: projectDocument
                        }
                    }
                }
            }
        }
    }
}
