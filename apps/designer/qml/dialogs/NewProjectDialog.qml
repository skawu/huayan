pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: dialog

    property color panelColor: "#0f1a25"
    property color panelAltColor: "#132332"
    property color borderColor: "#214767"
    property color highlightColor: "#2dc6ff"
    property color accentColor: "#20c997"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    property var templateCatalog: [
        { key: "", label: "Blank Page", description: "Start from an empty page." },
        { key: "overview-p0", label: "Overview P0 Template", description: "P0 central control overview starter." },
        { key: "overview", label: "Overview Template", description: "KPI and summary-first control room page." },
        { key: "process-p0", label: "Process P0 Template", description: "P0 conveyor and transfer starter." },
        { key: "process", label: "Process Template", description: "Flow, equipment, and chain monitoring page." },
        { key: "detail", label: "Detail Template", description: "Subsystem detail and data aggregation page." },
        { key: "video-p0", label: "Video P0 Template", description: "P0 joint video and monitoring starter." },
        { key: "video", label: "Video Template", description: "Video wall with alarms and status sidebars." }
    ]

    signal projectCreated(string name, string author, string description, string version, string templateKey)

    modal: true
    dim: true
    x: Math.round((parent.width - width) / 2)
    y: Math.round((parent.height - height) / 2)
    width: 480
    height: 520
    padding: 0

    background: Rectangle {
        radius: 16
        color: dialog.panelColor
        border.width: 1
        border.color: dialog.borderColor
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0
        spacing: 0

        // ── Header ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 52
            radius: 16
            color: dialog.panelAltColor

            Label {
                anchors.left: parent.left
                anchors.leftMargin: 20
                anchors.verticalCenter: parent.verticalCenter
                text: "New Project"
                color: dialog.inkColor
                font.pixelSize: 16
                font.bold: true
                font.family: dialog.headingFontFamily
            }
        }

        // ── Form body ──
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

            ColumnLayout {
                width: parent.width
                spacing: 12
                anchors.margins: 20
                anchors.topMargin: 16

                // Project Name
                Label {
                    text: "Project Name"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }
                TextField {
                    id: nameField
                    Layout.fillWidth: true
                    text: "Untitled Project"
                    color: dialog.inkColor
                    selectedTextColor: "#08111b"
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                    onAccepted: createBtn.forceActiveFocus()
                }

                // Author
                Label {
                    text: "Author"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }
                TextField {
                    id: authorField
                    Layout.fillWidth: true
                    placeholderText: "Optional"
                    placeholderTextColor: Qt.lighter(dialog.mutedInkColor, 1.3)
                    color: dialog.inkColor
                    selectedTextColor: "#08111b"
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                // Description
                Label {
                    text: "Description"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }
                TextArea {
                    id: descField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 60
                    placeholderText: "Optional project description"
                    placeholderTextColor: Qt.lighter(dialog.mutedInkColor, 1.3)
                    color: dialog.inkColor
                    selectedTextColor: "#08111b"
                    selectionColor: dialog.highlightColor
                    wrapMode: Text.WordWrap
                    background: Rectangle {
                        radius: 10
                        color: dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                // Version
                Label {
                    text: "Version"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }
                TextField {
                    id: versionField
                    Layout.fillWidth: true
                    text: "1.0.0"
                    color: dialog.inkColor
                    selectedTextColor: "#08111b"
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                // Template selection
                Label {
                    text: "Template"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }

                ListView {
                    id: templateListView
                    Layout.fillWidth: true
                    Layout.preferredHeight: 164
                    clip: true
                    spacing: 4
                    model: dialog.templateCatalog

                    delegate: Rectangle {
                        required property int index
                        required property var modelData

                        width: ListView.view.width
                        height: 38
                        radius: 8
                        color: {
                            if (templateListView.currentIndex === index)
                                return Qt.rgba(0.18, 0.48, 0.85, 0.25)
                            return "transparent"
                        }
                        border.width: templateListView.currentIndex === index ? 1 : 0
                        border.color: dialog.highlightColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 8

                            Rectangle {
                                width: 10
                                height: 10
                                radius: 5
                                color: dialog.highlightColor
                                visible: templateListView.currentIndex === index
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                Text {
                                    text: modelData.label
                                    color: dialog.inkColor
                                    font.pixelSize: 12
                                    font.bold: templateListView.currentIndex === index
                                    font.family: dialog.bodyFontFamily
                                }
                                Text {
                                    text: modelData.description
                                    color: dialog.mutedInkColor
                                    font.pixelSize: 10
                                    font.family: dialog.bodyFontFamily
                                    elide: Text.ElideRight
                                    visible: modelData.description.length > 0
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: templateListView.currentIndex = index
                        }
                    }

                    Component.onCompleted: currentIndex = 0
                }
            }
        }

        // ── Footer buttons ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 56
            radius: 16
            color: dialog.panelAltColor

            RowLayout {
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Button {
                    id: cancelBtn
                    text: "Cancel"
                    implicitWidth: 80
                    implicitHeight: 34
                    onClicked: dialog.close()

                    contentItem: Text {
                        text: cancelBtn.text
                        color: dialog.mutedInkColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: cancelBtn.down ? Qt.lighter(dialog.panelColor, 1.2) : dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Button {
                    id: createBtn
                    text: "Create"
                    implicitWidth: 100
                    implicitHeight: 34

                    contentItem: Text {
                        text: createBtn.text
                        color: "#08111b"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.bold: true
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: createBtn.down ? Qt.lighter(dialog.highlightColor, 1.15) : dialog.highlightColor
                    }

                    onClicked: {
                        var name = nameField.text.length > 0 ? nameField.text : "Untitled Project"
                        var author = authorField.text
                        var desc = descField.text
                        var version = versionField.text.length > 0 ? versionField.text : "1.0.0"
                        var templateKey = dialog.templateCatalog[templateListView.currentIndex].key
                        dialog.projectCreated(name, author, desc, version, templateKey)
                        dialog.close()
                    }
                }
            }
        }
    }
}
