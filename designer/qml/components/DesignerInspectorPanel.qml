pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool panelVisible: true
    property bool hasProject: false
    property string activeTab: "Properties"
    property string currentProjectName: ""
    property int themeIndex: 0
    property var projectTags: []
    property int selectedProjectTagIndex: -1
    property var projectTagDataTypes: []
    property string currentPageTemplateLabel: ""
    property var selectedItem: null
    property var selectedComponentMetadata: null
    property var selectedEditableMetadataFields: []
    property var bindingPropertyOptions: []
    property string bindingProperty: ""
    property string bindingTag: ""
    property var actionTriggerOptions: []
    property string actionTrigger: ""
    property string actionType: ""
    property string actionTarget: ""
    property string actionProperty: ""
    property string actionValue: ""
    property string panelColor: "#0d1d2b"
    property string panelAltColor: "#132332"
    property string panelSoftColor: "#153a54"
    property string borderColor: "#214767"
    property string highlightColor: "#2dc6ff"
    property string inkColor: "#dbe8f2"
    property string mutedInkColor: "#7e97ac"
    property string accentColor: "#20c997"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    signal hideRequested()
    signal projectNameChangedByUser(string name)
    signal themeSelectionChangedByUser(int index)
    signal addProjectTag()
    signal removeSelectedProjectTag()
    signal updateSelectedProjectTag(string fieldName, string fieldValue)
    signal updateSelectedMetadataProperty(string fieldName, string fieldType, string rawValue, string fallbackValue)
    signal selectedItemLabelChanged(string label)
    signal bindingPropertyChangedByUser(string propertyName)
    signal bindingTagChangedByUser(string tagName)
    signal applyBindingRequested()
    signal removeBindingRequested(string propertyName)
    signal clearBindingEditorRequested()
    signal actionTriggerChangedByUser(string triggerName)
    signal actionTypeChangedByUser(string actionType)
    signal actionTargetChangedByUser(string targetId)
    signal actionPropertyChangedByUser(string propertyName)
    signal actionValueChangedByUser(string valueText)
    signal applyActionRequested()
    signal removeActionRequested(string triggerName)
    signal clearActionEditorRequested()

    width: root.panelVisible ? 324 : 58
    color: root.panelColor
    border.width: 1
    border.color: root.borderColor

    ListModel {
        id: dataFlowModel

        Component.onCompleted: {
            append({ tag: "temperature", property: "text", status: "active", currentValue: "23.5", unit: "°C" })
            append({ tag: "motor_status", property: "visible", status: "active", currentValue: "1", unit: "" })
            append({ tag: "valve_position", property: "opacity", status: "warning", currentValue: "67.2", unit: "%" })
        }
    }

    Timer {
        id: mockRuntimeTimer
        interval: 1000
        running: true
        repeat: true

        onTriggered: {
            if (dataFlowModel.count === 0) return
            var idx = Math.floor(Math.random() * dataFlowModel.count)
            var entry = dataFlowModel.get(idx)

            if (entry.status === "disabled") return

            var newStatus = entry.status
            if (Math.random() < 0.15) {
                newStatus = Math.random() < 0.5 ? "warning" : "active"
            }

            var delta = (Math.random() - 0.5) * 10
            var newValue
            if (entry.unit === "°C") {
                newValue = (parseFloat(entry.currentValue) + delta).toFixed(1)
            } else if (entry.unit === "%") {
                newValue = Math.max(0, Math.min(100, parseFloat(entry.currentValue) + delta)).toFixed(1)
            } else {
                newValue = Math.random() < 0.5 ? "0" : "1"
            }

            dataFlowModel.setProperty(idx, "currentValue", newValue)
            dataFlowModel.setProperty(idx, "status", newStatus)
        }
    }

    Item {
        anchors.fill: parent
        visible: !root.hasProject

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 12

            Rectangle {
                implicitWidth: 48
                implicitHeight: 48
                radius: 12
                color: root.accentColor
                opacity: 0.15

                Text {
                    anchors.centerIn: parent
                    text: "ⓘ"
                    color: root.accentColor
                    font.pixelSize: 22
                    font.bold: true
                }
            }

            Text {
                text: "Inspector"
                color: root.inkColor
                font.pixelSize: 14
                font.bold: true
                font.family: root.headingFontFamily
                Layout.alignment: Qt.AlignHCenter
            }

            Text {
                text: "Open a project to access inspector features."
                color: root.mutedInkColor
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        visible: root.hasProject

        ColumnLayout {
            width: parent.width
            spacing: 10
            anchors.margins: 14

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: "Inspector"
                    font.pixelSize: 16
                    font.bold: true
                    color: root.inkColor
                    font.family: root.headingFontFamily
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    width: 64
                    height: 26
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "Hide"
                        color: root.mutedInkColor
                        font.pixelSize: 11
                        font.family: root.bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.hideRequested()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: ["Properties", "Bindings", "Actions", "Layout"]

                    delegate: Rectangle {
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 26
                        radius: 8
                        color: root.activeTab === modelData ? root.panelSoftColor : root.panelAltColor
                        border.width: 1
                        border.color: root.activeTab === modelData ? root.highlightColor : root.borderColor

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: root.activeTab === modelData ? root.inkColor : root.mutedInkColor
                            font.pixelSize: 10
                            font.bold: root.activeTab === modelData
                            font.family: root.bodyFontFamily
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.activeTab = modelData
                        }
                    }
                }
            }

            Item {
                visible: root.panelVisible
                Layout.fillWidth: true
                Layout.preferredHeight: 200

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "Project Panel"
                        color: root.mutedInkColor
                        font.pixelSize: 12
                    }
                }
            }

            Item {
                visible: root.panelVisible
                Layout.fillWidth: true
                Layout.preferredHeight: 200

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "Properties Panel"
                        color: root.mutedInkColor
                        font.pixelSize: 12
                    }
                }
            }

            Item {
                visible: root.panelVisible
                Layout.fillWidth: true
                Layout.preferredHeight: root.activeTab === "Bindings" ? 340 : 200

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab !== "Bindings"
                        spacing: 8

                        Text {
                            text: root.activeTab === "Properties" ? "Properties" : (root.activeTab === "Actions" ? "Actions" : "Layout")
                            color: root.inkColor
                            font.pixelSize: 14
                            font.bold: true
                            font.family: root.headingFontFamily
                        }

                        Text {
                            text: root.activeTab === "Properties" ? "Select an element to view its properties." :
                                  (root.activeTab === "Actions" ? "Define actions triggered by user interactions." :
                                  "Adjust element position and size.")
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: 40
                        }
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Bindings"
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: "Data Flow"
                                color: root.inkColor
                                font.pixelSize: 14
                                font.bold: true
                                font.family: root.headingFontFamily
                            }

                            Item { Layout.fillWidth: true }

                            RowLayout {
                                spacing: 6

                                Rectangle {
                                    implicitWidth: 14
                                    implicitHeight: 14
                                    radius: 7
                                    color: "#22c55e"
                                }

                                Text {
                                    text: "Live"
                                    color: "#22c55e"
                                    font.pixelSize: 10
                                    font.family: root.bodyFontFamily
                                }
                            }

                            Rectangle {
                                implicitWidth: 66
                                implicitHeight: 26
                                radius: 8
                                color: root.highlightColor
                                border.width: 1
                                border.color: root.highlightColor

                                Text {
                                    anchors.centerIn: parent
                                    text: "Add +"
                                    color: "#08111b"
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        var newTag = "tag_" + (dataFlowModel.count + 1)
                                        dataFlowModel.append({
                                            tag: newTag,
                                            property: "value",
                                            status: "active",
                                            currentValue: (Math.random() * 100).toFixed(1),
                                            unit: "%"
                                        })
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                implicitHeight: 22
                                radius: 6
                                color: root.panelColor

                                RowLayout {
                                    anchors.centerIn: parent
                                    spacing: 6

                                    Text {
                                        text: "SOURCE"
                                        color: root.mutedInkColor
                                        font.pixelSize: 9
                                        font.bold: true
                                        font.family: root.bodyFontFamily
                                    }
                                }
                            }

                            Text {
                                text: ""
                                color: root.mutedInkColor
                                font.pixelSize: 9
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                implicitHeight: 22
                                radius: 6
                                color: root.panelColor

                                RowLayout {
                                    anchors.centerIn: parent
                                    spacing: 6

                                    Text {
                                        text: "TARGET"
                                        color: root.mutedInkColor
                                        font.pixelSize: 9
                                        font.bold: true
                                        font.family: root.bodyFontFamily
                                    }
                                }
                            }
                        }

                        ListView {
                            id: dataFlowList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            model: dataFlowModel
                            spacing: 6
                            clip: true

                            delegate: Rectangle {
                                width: dataFlowList.width
                                implicitHeight: 48
                                radius: 8
                                color: root.panelColor
                                border.width: 1
                                border.color: statusColor
                                opacity: model.status === "disabled" ? 0.5 : 1.0

                                property string statusColor: model.status === "active" ? "#22c55e" :
                                                            (model.status === "warning" ? "#f59e0b" : "#6b7280")

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 6

                                    Rectangle {
                                        implicitWidth: 8
                                        implicitHeight: 8
                                        radius: 4
                                        color: parent.parent.statusColor
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 100
                                        spacing: 2

                                        Text {
                                            text: model.tag
                                            color: model.status === "disabled" ? root.mutedInkColor : "#93c5fd"
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: root.bodyFontFamily
                                        }

                                        Text {
                                            text: model.currentValue + " " + model.unit
                                            color: model.status === "active" ? "#22c55e" :
                                                   (model.status === "warning" ? "#f59e0b" : root.mutedInkColor)
                                            font.pixelSize: 11
                                            font.family: root.monoFontFamily
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.preferredWidth: 24
                                        spacing: 0

                                        Text {
                                            text: "─────►"
                                            color: model.status === "active" ? "#22c55e" :
                                                   (model.status === "warning" ? "#f59e0b" : "#4a5568")
                                            font.pixelSize: 11
                                            font.family: root.bodyFontFamily
                                            Layout.alignment: Qt.AlignHCenter
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 80
                                        spacing: 2

                                        Text {
                                            text: model.property
                                            color: model.status === "disabled" ? root.mutedInkColor : "#86efac"
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: root.bodyFontFamily
                                        }

                                        Text {
                                            text: "→ " + model.property
                                            color: root.mutedInkColor
                                            font.pixelSize: 10
                                            font.family: root.bodyFontFamily
                                        }
                                    }

                                    Rectangle {
                                        implicitWidth: 20
                                        implicitHeight: 20
                                        radius: 4
                                        color: "#e53e3e"

                                        Text {
                                            anchors.centerIn: parent
                                            text: "×"
                                            color: "#ffffff"
                                            font.pixelSize: 11
                                            font.bold: true
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: dataFlowModel.remove(index)
                                        }
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        var statuses = ["active", "warning", "disabled"]
                                        var currentIdx = statuses.indexOf(model.status)
                                        model.status = statuses[(currentIdx + 1) % 3]
                                    }
                                }
                            }
                        }

                        Text {
                            visible: dataFlowModel.count === 0
                            text: "No data flows yet. Click \"Add\" to create one."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: 20
                        }
                    }
                }
            }
        }
    }
}
