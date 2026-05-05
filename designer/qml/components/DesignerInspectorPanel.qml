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
                Layout.preferredHeight: root.activeTab === "Properties" ? 300 : 200

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Properties"
                        spacing: 8

                        Text {
                            text: "Properties"
                            color: root.inkColor
                            font.pixelSize: 14
                            font.bold: true
                            font.family: root.headingFontFamily
                        }

                        Text {
                            text: "Select an element to view its properties."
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
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: "Bindings"
                                color: root.inkColor
                                font.pixelSize: 14
                                font.bold: true
                                font.family: root.headingFontFamily
                            }

                            Item { Layout.fillWidth: true }

                            Rectangle {
                                implicitWidth: 70
                                implicitHeight: 28
                                radius: 8
                                color: root.highlightColor
                                border.width: 1
                                border.color: root.highlightColor

                                Text {
                                    anchors.centerIn: parent
                                    text: "Add +"
                                    color: "#08111b"
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        root.clearBindingEditorRequested()
                                    }
                                }
                            }
                        }

                        Text {
                            text: "Bind element properties to data sources."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            wrapMode: Text.Wrap
                        }

                        Item { Layout.fillHeight: true }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 8
                            visible: false

                            Text {
                                text: "No bindings yet"
                                color: root.inkColor
                                font.pixelSize: 12
                                font.bold: true
                                font.family: root.headingFontFamily
                                Layout.alignment: Qt.AlignHCenter
                            }

                            Text {
                                text: "Click Add to create a binding."
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                                Layout.alignment: Qt.AlignHCenter
                            }
                        }
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Actions"
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: "Actions"
                                color: root.inkColor
                                font.pixelSize: 14
                                font.bold: true
                                font.family: root.headingFontFamily
                            }

                            Item { Layout.fillWidth: true }

                            Rectangle {
                                implicitWidth: 70
                                implicitHeight: 28
                                radius: 8
                                color: root.accentColor
                                border.width: 1
                                border.color: root.accentColor

                                Text {
                                    anchors.centerIn: parent
                                    text: "Add +"
                                    color: "#08111b"
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        root.clearActionEditorRequested()
                                    }
                                }
                            }
                        }

                        Text {
                            text: "Define actions triggered by user interactions."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            wrapMode: Text.Wrap
                        }

                        Item { Layout.fillHeight: true }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 8
                            visible: false

                            Text {
                                text: "No actions yet"
                                color: root.inkColor
                                font.pixelSize: 12
                                font.bold: true
                                font.family: root.headingFontFamily
                                Layout.alignment: Qt.AlignHCenter
                            }

                            Text {
                                text: "Click Add to create an action."
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                                Layout.alignment: Qt.AlignHCenter
                            }
                        }
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Layout"
                        spacing: 8

                        Text {
                            text: "Layout"
                            color: root.inkColor
                            font.pixelSize: 14
                            font.bold: true
                            font.family: root.headingFontFamily
                        }

                        Text {
                            text: "Adjust element position and size."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: 40
                        }
                    }
                }
            }
        }
    }
}
