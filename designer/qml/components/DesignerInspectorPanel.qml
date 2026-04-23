pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool panelVisible: true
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

    ScrollView {
        anchors.fill: parent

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
                Layout.preferredHeight: 200

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "Bindings & Actions Panel"
                        color: root.mutedInkColor
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
