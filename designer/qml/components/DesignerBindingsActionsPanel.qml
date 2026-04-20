pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var selectedComponentMetadata: ({})
    property var selectedItem: null
    property var bindingPropertyOptions: []
    property string bindingProperty: ""
    property string bindingTag: ""
    property var actionTriggerOptions: []
    property string actionTrigger: ""
    property string actionType: "setProperty"
    property string actionTarget: ""
    property string actionProperty: ""
    property string actionValue: ""
    property color panelColor: "#102637"
    property color panelAltColor: "#132332"
    property color borderColor: "#214767"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property color accentColor: "#2dc6ff"
    property string headingFontFamily: "Microsoft YaHei UI"
    property string bodyFontFamily: "Microsoft YaHei UI"

    signal bindingPropertyChangedByUser(string propertyName)
    signal bindingTagChangedByUser(string tagName)
    signal applyBindingRequested()
    signal actionTriggerChangedByUser(string triggerName)
    signal actionTypeChangedByUser(string actionType)
    signal actionTargetChangedByUser(string targetId)
    signal actionPropertyChangedByUser(string propertyName)
    signal actionValueChangedByUser(string valueText)
    signal applyActionRequested()

    Layout.fillWidth: true
    Layout.fillHeight: true
    radius: 14
    color: panelAltColor
    border.width: 1
    border.color: borderColor
    implicitHeight: 300

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label {
            text: root.selectedComponentMetadata.title ? ("绑定与动作 | " + root.selectedComponentMetadata.title) : "绑定与动作"
            color: root.inkColor
            font.pixelSize: 13
            font.bold: true
            font.family: root.headingFontFamily
        }

        Rectangle {
            Layout.fillWidth: true
            radius: 10
            color: root.panelColor
            border.width: 1
            border.color: root.borderColor
            implicitHeight: 112

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    text: "最小绑定配置"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                ComboBox {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.bindingPropertyOptions.length > 0
                    model: root.bindingPropertyOptions
                    currentIndex: Math.max(0, root.bindingPropertyOptions.indexOf(root.bindingProperty))
                    onActivated: root.bindingPropertyChangedByUser(currentText)
                }

                TextField {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.bindingProperty.length > 0
                    placeholderText: "标签名，例如 motor_status"
                    text: root.bindingTag
                    color: root.inkColor
                    font.family: root.bodyFontFamily
                    onTextChanged: root.bindingTagChangedByUser(text)
                    background: Rectangle {
                        radius: 8
                        color: root.panelAltColor
                        border.width: 1
                        border.color: root.borderColor
                    }
                }

                Button {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.bindingProperty.length > 0 && root.bindingTag.length > 0
                    text: "应用绑定"
                    onClicked: root.applyBindingRequested()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: 10
            color: root.panelColor
            border.width: 1
            border.color: root.borderColor
            implicitHeight: 176

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    text: "最小动作配置"
                    color: root.inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                ComboBox {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.actionTriggerOptions.length > 0
                    model: root.actionTriggerOptions
                    currentIndex: Math.max(0, root.actionTriggerOptions.indexOf(root.actionTrigger))
                    onActivated: root.actionTriggerChangedByUser(currentText)
                }

                ComboBox {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null
                    model: ["toggleVisible", "setProperty", "switchPage", "writeTag"]
                    currentIndex: Math.max(0, ["toggleVisible", "setProperty", "switchPage", "writeTag"].indexOf(root.actionType))
                    onActivated: root.actionTypeChangedByUser(currentText)
                }

                TextField {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null
                    visible: root.actionType !== "switchPage"
                    placeholderText: root.actionType === "writeTag" ? "目标标签（可选）" : "目标组件 ID（可选）"
                    text: root.actionTarget
                    color: root.inkColor
                    font.family: root.bodyFontFamily
                    onTextChanged: root.actionTargetChangedByUser(text)
                    background: Rectangle {
                        radius: 8
                        color: root.panelAltColor
                        border.width: 1
                        border.color: root.borderColor
                    }
                }

                TextField {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null
                    visible: root.actionType === "setProperty"
                    placeholderText: "属性名"
                    text: root.actionProperty
                    color: root.inkColor
                    font.family: root.bodyFontFamily
                    onTextChanged: root.actionPropertyChangedByUser(text)
                    background: Rectangle {
                        radius: 8
                        color: root.panelAltColor
                        border.width: 1
                        border.color: root.borderColor
                    }
                }

                TextField {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null
                    placeholderText: root.actionType === "switchPage" ? "页面 ID" : (root.actionType === "writeTag" ? "写入值" : "动作值")
                    text: root.actionValue
                    color: root.inkColor
                    font.family: root.bodyFontFamily
                    onTextChanged: root.actionValueChangedByUser(text)
                    background: Rectangle {
                        radius: 8
                        color: root.panelAltColor
                        border.width: 1
                        border.color: root.borderColor
                    }
                }

                Button {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.actionTrigger.length > 0 && root.actionType.length > 0
                    text: "应用动作"
                    onClicked: root.applyActionRequested()
                }
            }
        }
    }
}
