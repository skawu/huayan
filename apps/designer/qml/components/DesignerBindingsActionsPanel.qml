pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../apps/common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property var selectedComponentMetadata: ({})
    property var selectedItem: null
    property var bindingPropertyOptions: []
    property string bindingProperty: ""
    property string bindingTag: ""
    property string bindingSourcePath: ""
    property string bindingFallback: ""
    property var actionTriggerOptions: []
    property string actionTrigger: ""
    property string actionType: "setProperty"
    property string actionTarget: ""
    property string actionProperty: ""
    property string actionValue: ""
    property var projectTags: []
    property color panelColor: tokens.colorBgPanel
    property color panelAltColor: tokens.colorBgPanelAlt
    property color borderColor: tokens.colorBorder
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property color accentColor: tokens.colorAccent
    property string headingFontFamily: "Microsoft YaHei UI"
    property string bodyFontFamily: "Microsoft YaHei UI"
    property string monoFontFamily: "Cascadia Mono"

    signal bindingPropertyChangedByUser(string propertyName)
    signal bindingTagChangedByUser(string tagName)
    signal bindingSourcePathChangedByUser(string sourcePath)
    signal bindingFallbackChangedByUser(string fallback)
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
    implicitHeight: 600

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: tokens.spaceMd
        spacing: tokens.spaceSm

        Label {
            text: root.selectedComponentMetadata.title ? ("绑定与动作 | " + root.selectedComponentMetadata.title) : "绑定与动作"
            color: inkColor
            font.pixelSize: tokens.fontMd
            font.bold: true
            font.family: headingFontFamily
        }

        Rectangle {
            Layout.fillWidth: true
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            implicitHeight: bindingSectionHeight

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

                    Item { Layout.fillWidth: true }

                    RowLayout {
                        spacing: 4

                        Rectangle {
                            implicitWidth: 10
                            implicitHeight: 10
                            radius: 5
                            color: tokens.colorSuccess
                        }

                        Text {
                            text: "Live"
                            color: tokens.colorSuccess
                            font.pixelSize: tokens.fontXs
                            font.family: root.bodyFontFamily
                        }
                    }

                    Button {
                        text: "清空"
                        enabled: root.selectedItem !== null && root.bindingProperty.length > 0
                        onClicked: {
                            root.clearBindingEditorRequested()
                            root.bindingProperty = ""
                            root.bindingTag = ""
                            root.bindingSourcePath = ""
                            root.bindingFallback = ""
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: tokens.spaceSm
                    rowSpacing: tokens.spaceXs

                    Label {
                        text: "属性"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    ComboBox {
                        id: bindingPropertyCombo
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null && root.bindingPropertyOptions.length > 0
                        model: root.bindingPropertyOptions
                        currentIndex: Math.max(0, root.bindingPropertyOptions.indexOf(root.bindingProperty))
                        onActivated: {
                            root.bindingPropertyChangedByUser(currentText)
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "标签"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    ComboBox {
                        id: bindingTagCombo
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null && root.projectTags.length > 0
                        model: root.projectTags
                        currentIndex: Math.max(0, root.projectTags.indexOf(root.bindingTag))
                        onActivated: {
                            root.bindingTagChangedByUser(currentText)
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "SourcePath"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: bindingSourcePathField
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        placeholderText: "data.value"
                        text: root.bindingSourcePath
                        color: root.inkColor
                        font.family: root.monoFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: root.bindingSourcePathChangedByUser(text)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "Fallback"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: bindingFallbackField
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        placeholderText: "默认值（可选）"
                        text: root.bindingFallback
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: root.bindingFallbackChangedByUser(text)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }
                }

                Button {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.bindingProperty.length > 0 && root.bindingTag.length > 0
                    text: root.bindingProperty.length > 0 && root.bindingTag.length > 0 ? "更新绑定" : "添加绑定"
                    onClicked: root.applyBindingRequested()
                }

                Label {
                    Layout.fillWidth: true
                    text: "现有绑定："
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    visible: root.bindingEntries().length > 0
                }

                ListView {
                    id: bindingList
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(root.bindingEntries().length * 36, 108)
                    model: root.bindingEntries()
                    spacing: 4
                    clip: true
                    visible: root.bindingEntries().length > 0

                    delegate: Rectangle {
                        width: bindingList.width
                        implicitHeight: 32
                        radius: tokens.radiusSm
                        color: root.bindingProperty === modelData.propertyName ? root.panelAltColor : "transparent"
                        border.width: 1
                        border.color: root.bindingProperty === modelData.propertyName ? root.accentColor : root.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: tokens.spaceXs
                            spacing: tokens.spaceXs

                            MouseArea {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: {
                                    root.bindingPropertyChangedByUser(modelData.propertyName)
                                    root.bindingTagChangedByUser(modelData.tag)
                                    root.bindingSourcePathChangedByUser(modelData.sourcePath || "")
                                    root.bindingFallbackChangedByUser(modelData.fallback || "")
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    text: modelData.propertyName
                                    color: root.inkColor
                                    font.pixelSize: tokens.fontXs
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: modelData.tag + (modelData.sourcePath ? " → " + modelData.sourcePath : "")
                                    color: root.accentColor
                                    font.pixelSize: tokens.fontXs - 1
                                    font.family: root.monoFontFamily
                                }
                            }

                            ToolButton {
                                text: "×"
                                onClicked: root.removeBindingRequested(modelData.propertyName)
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            implicitHeight: actionSectionHeight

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

                    Item { Layout.fillWidth: true }

                    Button {
                        text: "清空"
                        enabled: root.selectedItem !== null && root.actionTrigger.length > 0
                        onClicked: {
                            root.clearActionEditorRequested()
                            root.actionTrigger = ""
                            root.actionType = "setProperty"
                            root.actionTarget = ""
                            root.actionProperty = ""
                            root.actionValue = ""
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: tokens.spaceSm
                    rowSpacing: tokens.spaceXs

                    Label {
                        text: "触发器"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    ComboBox {
                        id: actionTriggerCombo
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null && root.actionTriggerOptions.length > 0
                        model: root.actionTriggerOptions
                        currentIndex: Math.max(0, root.actionTriggerOptions.indexOf(root.actionTrigger))
                        onActivated: root.actionTriggerChangedByUser(currentText)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "动作类型"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    ComboBox {
                        id: actionTypeCombo
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        model: ["writeTag", "setProperty", "switchPage"]
                        currentIndex: actionTypeIndex(root.actionType)
                        onActivated: root.actionTypeChangedByUser(currentText)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: root.actionType === "writeTag" ? "目标标签" : (root.actionType === "switchPage" ? "页面ID" : "目标组件")
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: actionTargetField
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        visible: root.actionType !== "switchPage" || root.actionType === ""
                        placeholderText: root.actionType === "writeTag" ? "标签名" : "组件ID"
                        text: root.actionTarget
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: root.actionTargetChangedByUser(text)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "属性名"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                        visible: root.actionType === "setProperty"
                    }

                    TextField {
                        id: actionPropertyField
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        visible: root.actionType === "setProperty"
                        placeholderText: "visible, text, value..."
                        text: root.actionProperty
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: root.actionPropertyChangedByUser(text)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: root.actionType === "switchPage" ? "页面ID" : (root.actionType === "writeTag" ? "写入值" : "动作值")
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: actionValueField
                        Layout.fillWidth: true
                        enabled: root.selectedItem !== null
                        placeholderText: root.actionType === "switchPage" ? "page_1" : "0, true, hello..."
                        text: root.actionValue
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: root.actionValueChangedByUser(text)
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }
                }

                Button {
                    Layout.fillWidth: true
                    enabled: root.selectedItem !== null && root.actionTrigger.length > 0 && root.actionType.length > 0
                    text: root.actionTrigger.length > 0 ? "更新动作" : "添加动作"
                    onClicked: root.applyActionRequested()
                }

                Label {
                    Layout.fillWidth: true
                    text: "现有动作："
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    visible: root.actionEntries().length > 0
                }

                ListView {
                    id: actionList
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(root.actionEntries().length * 36, 108)
                    model: root.actionEntries()
                    spacing: 4
                    clip: true
                    visible: root.actionEntries().length > 0

                    delegate: Rectangle {
                        width: actionList.width
                        implicitHeight: 32
                        radius: tokens.radiusSm
                        color: root.actionTrigger === modelData.trigger ? root.panelAltColor : "transparent"
                        border.width: 1
                        border.color: root.actionTrigger === modelData.trigger ? root.accentColor : root.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: tokens.spaceXs
                            spacing: tokens.spaceXs

                            MouseArea {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: {
                                    root.actionTriggerChangedByUser(modelData.trigger)
                                    root.actionTypeChangedByUser(modelData.type)
                                    root.actionTargetChangedByUser(modelData.target || "")
                                    root.actionPropertyChangedByUser(modelData.property || "")
                                    root.actionValueChangedByUser(modelData.value || "")
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    text: modelData.trigger + " → " + modelData.type
                                    color: root.inkColor
                                    font.pixelSize: tokens.fontXs
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: (modelData.target ? modelData.target : "") + (modelData.value ? " = " + modelData.value : "")
                                    color: root.accentColor
                                    font.pixelSize: tokens.fontXs - 1
                                    font.family: root.monoFontFamily
                                }
                            }

                            ToolButton {
                                text: "×"
                                onClicked: root.removeActionRequested(modelData.trigger)
                            }
                        }
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }

    property int bindingSectionHeight: 340
    property int actionSectionHeight: 380

    function actionTypeIndex(value) {
        const options = ["writeTag", "setProperty", "switchPage"]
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
                tag: bindingValue && bindingValue.tag ? String(bindingValue.tag) : "",
                sourcePath: bindingValue && bindingValue.sourcePath ? String(bindingValue.sourcePath) : "",
                fallback: bindingValue && bindingValue.fallbackValue !== undefined ? String(bindingValue.fallbackValue) : ""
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
                property: actionSpec.property ? String(actionSpec.property) : "",
                value: actionSpec.value !== undefined ? String(actionSpec.value) : (actionSpec.pageId ? String(actionSpec.pageId) : "")
            })
        }
        return entries
    }
}
