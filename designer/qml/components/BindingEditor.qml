pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool visible: false
    property var tagOptions: []
    property var propertyOptions: []
    property string selectedTag: ""
    property string selectedProperty: ""
    property string sourcePath: ""
    property string fallbackValue: ""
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

    signal saveRequested()
    signal cancelRequested()

    anchors.fill: parent
    color: "#88000000"

    Rectangle {
        id: drawer
        width: 360
        height: parent.height
        anchors.right: parent.left
        color: root.panelColor
        border.width: 1
        border.color: root.borderColor

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 16

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                color: "transparent"

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Add Binding"
                    color: root.inkColor
                    font.pixelSize: 18
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    implicitWidth: 32
                    implicitHeight: 32
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "X"
                        color: root.mutedInkColor
                        font.pixelSize: 14
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.cancelRequested()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: root.borderColor
            }

            ColumnLayout {
                spacing: 8

                Text {
                    text: "Tag"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                Rectangle {
                    implicitWidth: parent.width
                    implicitHeight: 40
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    ComboBox {
                        anchors.fill: parent
                        anchors.margins: 4
                        model: root.tagOptions.length > 0 ? root.tagOptions : ["Select tag..."]
                        currentIndex: 0
                        onCurrentTextChanged: {
                            if (currentIndex > 0) {
                                root.selectedTag = currentText
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                spacing: 8

                Text {
                    text: "Property"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                Rectangle {
                    implicitWidth: parent.width
                    implicitHeight: 40
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    ComboBox {
                        anchors.fill: parent
                        anchors.margins: 4
                        model: root.propertyOptions.length > 0 ? root.propertyOptions : ["Select property..."]
                        currentIndex: 0
                        onCurrentTextChanged: {
                            if (currentIndex > 0) {
                                root.selectedProperty = currentText
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                spacing: 8

                Text {
                    text: "Source Path"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                Rectangle {
                    implicitWidth: parent.width
                    implicitHeight: 40
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    TextInput {
                        anchors.fill: parent
                        anchors.margins: 10
                        text: root.sourcePath
                        color: root.inkColor
                        font.pixelSize: 13
                        font.family: root.bodyFontFamily
                        verticalAlignment: Text.AlignVCenter
                        onTextChanged: root.sourcePath = text
                    }
                }
            }

            ColumnLayout {
                spacing: 8

                Text {
                    text: "Fallback Value"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                Rectangle {
                    implicitWidth: parent.width
                    implicitHeight: 40
                    radius: 8
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    TextInput {
                        anchors.fill: parent
                        anchors.margins: 10
                        text: root.fallbackValue
                        color: root.inkColor
                        font.pixelSize: 13
                        font.family: root.bodyFontFamily
                        verticalAlignment: Text.AlignVCenter
                        onTextChanged: root.fallbackValue = text
                    }
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                spacing: 12

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 44
                    radius: 10
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "Cancel"
                        color: root.inkColor
                        font.pixelSize: 14
                        font.bold: true
                        font.family: root.bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.cancelRequested()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 44
                    radius: 10
                    color: root.highlightColor
                    border.width: 1
                    border.color: root.highlightColor

                    Text {
                        anchors.centerIn: parent
                        text: "Save"
                        color: "#08111b"
                        font.pixelSize: 14
                        font.bold: true
                        font.family: root.bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.saveRequested()
                    }
                }
            }
        }
    }

    states: State {
        name: "visible"
        when: root.visible
        PropertyChanges { target: drawer; anchors.right: parent.right }
    }

    transitions: Transition {
        from: ""
        to: "visible"
        reversible: true
        PropertyAnimation {
            target: drawer
            property: "anchors.right"
            duration: 250
            easing.type: Easing.OutQuad
        }
    }
}
