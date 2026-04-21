pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../shared/designtokens" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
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
    property color panelColor: tokens.colorBgPanel
    property color panelAltColor: tokens.colorBgPanelAlt
    property color borderColor: tokens.colorBorder
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property color accentColor: tokens.colorAccent
    property string headingFontFamily: "Microsoft YaHei UI"
    property string bodyFontFamily: "Microsoft YaHei UI"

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

    Layout.fillWidth: true
    Layout.fillHeight: true
    radius: tokens.radiusLg
    color: panelAltColor
    border.width: 1
    border.color: borderColor
    implicitHeight: 460

    function actionTypeIndex(value) {
        const options = ["toggleVisible", "setProperty", "switchPage", "writeTag"]
        return Math.max(0, options.indexOf(value))
    }

    function bindingEntries() {
        if (!root.selectedItem || !root.selectedItem.nodeData || !root.selectedItem.nodeData.bindings) {
            return []
        }

        const entries = []
        const bindingMap = root.selectedItem.nodeData.bindings
        for (let propertyName in bindingMap) {
            const bindingValue = bindingMap[propertyName]
            entries.push({
                propertyName: propertyName,
                propertyLabel: propertyName,
                tag: bindingValue && bindingValue.tag ? String(bindingValue.tag) : ""
            })
        }
        return entries
    }

    function actionEntries() {
        if (!root.selectedItem || !root.selectedItem.nodeData || !root.selectedItem.nodeData.actions) {
            return []
        }

        const entries = []
        const actionMap = root.selectedItem.nodeData.actions
        for (let triggerName in actionMap) {
            let actionSpec = actionMap[triggerName]
            if (Array.isArray(actionSpec)) {
                actionSpec = actionSpec.length > 0 ? actionSpec[0] : null
            }
            if (!actionSpec) {
                continue
            }

            entries.push({
                trigger: triggerName,
                type: actionSpec.type ? String(actionSpec.type) : "",
                target: actionSpec.targetId ? String(actionSpec.targetId) : (actionSpec.tag ? String(actionSpec.tag) : ""),
                propertyName: actionSpec.property ? String(actionSpec.property) : "",
                valueText: actionSpec.value !== undefined ? String(actionSpec.value) : (actionSpec.pageId ? String(actionSpec.pageId) : "")
            })
        }
        return entries
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: tokens.spaceMd
        spacing: tokens.spaceSm

        Label {
            text: root.selectedComponentMetadata.title ? ("绑定与动作 | " + root.selectedComponentMetadata.title) : "绑定与动作"
            color: root.inkColor
            font.pixelSize: tokens.fontMd
            font.bold: true
            font.family: root.headingFontFamily
        }

        Rectangle {
            Layout.fillWidth: true
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            implicitHeight: 190

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: tokens.spaceMd
                spacing: tokens.spaceXs

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "绑定配置"
                        color: root.inkColor
                        font.pixelSize: tokens.fontSm
                        font.bold: true
                        font.family: root.headingFontFamily
                    }

                    Rectangle { Layout.fillWidth: true; color: "transparent" }

                    Button {
                        text: "清空编辑"
                        enabled: root.selectedItem !== null
                        onClicked: root.clearBindingEditorRequested()
                    }
                }

                Repeater {
                    model: root.bindingEntries()

                    delegate: Rectangle {
                        id: bindingRow
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 30
                        radius: tokens.radiusSm
                        color: root.bindingProperty === modelData.propertyName ? root.panelAltColor : "transparent"
                        border.width: tokens.borderThin
                        border.color: root.bindingProperty === modelData.propertyName ? root.accentColor : root.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: tokens.spaceMd
                            anchors.rightMargin: tokens.spaceSm
                            spacing: tokens.spaceSm

                            MouseArea {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: {
                                    root.bindingPropertyChangedByUser(bindingRow.modelData.propertyName)
                                    root.bindingTagChangedByUser(bindingRow.modelData.tag)
                                }
                            }

                            Text {
                                text: bindingRow.modelData.propertyLabel
                                color: root.inkColor
                                font.pixelSize: tokens.fontSm
                                font.family: root.bodyFontFamily
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                color: "transparent"
                            }

                            Text {
                                text: bindingRow.modelData.tag
                                color: root.accentColor
                                font.pixelSize: tokens.fontSm
                                font.family: root.bodyFontFamily
                            }

                            ToolButton {
                                text: "删"
                                onClicked: root.removeBindingRequested(bindingRow.modelData.propertyName)
                            }
                        }
                    }
                }

                Label {
                    visible: root.bindingEntries().length === 0
                    text: "当前组件还没有绑定。"
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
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
                        radius: tokens.radiusSm
                        color: root.panelAltColor
                        border.width: tokens.borderThin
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
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            implicitHeight: 248

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: tokens.spaceMd
                spacing: tokens.spaceXs

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "动作配置"
                        color: root.inkColor
                        font.pixelSize: tokens.fontSm
                        font.bold: true
                        font.family: root.headingFontFamily
                    }

                    Rectangle { Layout.fillWidth: true; color: "transparent" }

                    Button {
                        text: "清空编辑"
                        enabled: root.selectedItem !== null
                        onClicked: root.clearActionEditorRequested()
                    }
                }

                Repeater {
                    model: root.actionEntries()

                    delegate: Rectangle {
                        id: actionRow
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: tokens.radiusSm
                        color: root.actionTrigger === modelData.trigger ? root.panelAltColor : "transparent"
                        border.width: tokens.borderThin
                        border.color: root.actionTrigger === modelData.trigger ? root.accentColor : root.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: tokens.spaceMd
                            anchors.rightMargin: tokens.spaceSm
                            spacing: tokens.spaceSm

                            MouseArea {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: {
                                    root.actionTriggerChangedByUser(actionRow.modelData.trigger)
                                    root.actionTypeChangedByUser(actionRow.modelData.type)
                                    root.actionTargetChangedByUser(actionRow.modelData.target)
                                    root.actionPropertyChangedByUser(actionRow.modelData.propertyName)
                                    root.actionValueChangedByUser(actionRow.modelData.valueText)
                                }
                            }

                            Text {
                                text: actionRow.modelData.trigger
                                color: root.inkColor
                                font.pixelSize: tokens.fontSm
                                font.family: root.bodyFontFamily
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                color: "transparent"
                            }

                            Text {
                                text: actionRow.modelData.type
                                color: root.accentColor
                                font.pixelSize: tokens.fontSm
                                font.family: root.bodyFontFamily
                            }

                            ToolButton {
                                text: "删"
                                onClicked: root.removeActionRequested(actionRow.modelData.trigger)
                            }
                        }
                    }
                }

                Label {
                    visible: root.actionEntries().length === 0
                    text: "当前组件还没有动作。"
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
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
                    currentIndex: root.actionTypeIndex(root.actionType)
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
                        radius: tokens.radiusSm
                        color: root.panelAltColor
                        border.width: tokens.borderThin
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
                        radius: tokens.radiusSm
                        color: root.panelAltColor
                        border.width: tokens.borderThin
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
                        radius: tokens.radiusSm
                        color: root.panelAltColor
                        border.width: tokens.borderThin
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
