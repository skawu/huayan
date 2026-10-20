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
    property string currentProjectAuthor: ""
    property string currentProjectDescription: ""
    property string currentProjectVersion: ""
    property string currentProjectCreated: ""
    property string currentProjectModified: ""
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
    property string bindingSourcePath: ""
    property string bindingFallback: ""
    property var actionTriggerOptions: []
    property string actionTrigger: ""
    property string actionType: ""
    property string actionTarget: ""
    property string actionProperty: ""
    property string actionValue: ""
    // D114-b=A：这些是**颜色**而非字符串（原 `property string` 属既存缺陷，token 化会产生
    // `string ← QColor` 类型错误）⇒ 类型修正为 `property color` 并 token 化。
    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.shadowColorBase
    property color panelSoftColor: tokens.colorBgPanelAlt
    property color borderColor: tokens.pageSurfacePanelRaised
    property color highlightColor: tokens.pageAccentPrimary
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property color accentColor: tokens.pageAccentStrong
    property string headingFontFamily: "Segoe UI"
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
    signal bindingSourcePathChangedByUser(string sourcePath)
    signal bindingFallbackChangedByUser(string fallbackValue)
    signal bindingTransformExpressionChangedByUser(string expr)
    signal bindingEnabledChangedByUser(bool enabled)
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
        running: false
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
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 26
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
                Layout.preferredHeight: 230

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 4

                        Text {
                            text: "Project"
                            color: root.inkColor
                            font.pixelSize: 14
                            font.bold: true
                            font.family: root.headingFontFamily
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 6
                            rowSpacing: 3

                            Text { text: "Name"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
                            Text { text: root.currentProjectName; color: root.inkColor; font.pixelSize: 10; font.family: root.bodyFontFamily; elide: Text.ElideRight; Layout.fillWidth: true }

                            Text { text: "Author"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
                            Text { text: root.currentProjectAuthor || "(not set)"; color: root.inkColor; font.pixelSize: 10; font.family: root.bodyFontFamily; elide: Text.ElideRight; Layout.fillWidth: true }

                            Text { text: "Version"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
                            Text { text: root.currentProjectVersion; color: root.inkColor; font.pixelSize: 10; font.family: root.bodyFontFamily; elide: Text.ElideRight; Layout.fillWidth: true }

                            Text { text: "Created"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
                            Text { text: root.currentProjectCreated ? root.currentProjectCreated.substring(0, 10) : "(new)"; color: root.inkColor; font.pixelSize: 10; font.family: root.bodyFontFamily; elide: Text.ElideRight; Layout.fillWidth: true }

                            Text { text: "Modified"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
                            Text { text: root.currentProjectModified ? root.currentProjectModified.substring(0, 10) : "(new)"; color: root.inkColor; font.pixelSize: 10; font.family: root.bodyFontFamily; elide: Text.ElideRight; Layout.fillWidth: true }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.currentProjectDescription || "(no description)"
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.family: root.bodyFontFamily
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                            maximumLineCount: 3
                        }
                    }
                }
            }

            Item {
                visible: root.panelVisible
                Layout.fillWidth: true
                Layout.preferredHeight: 400

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: root.panelAltColor
                    border.width: 1
                    border.color: root.borderColor

                    DesignerPropertiesPanel {
                        visible: root.activeTab === "Properties"
                        anchors.fill: parent
                        anchors.margins: 12
                        selectedItem: root.selectedItem
                        selectedComponentMetadata: root.selectedComponentMetadata
                        selectedEditableMetadataFields: root.selectedEditableMetadataFields
                        panelColor: root.panelAltColor
                        panelAltColor: root.panelAltColor
                        borderColor: root.borderColor
                        inkColor: root.inkColor
                        mutedInkColor: root.mutedInkColor
                        accentColor: root.accentColor
                        highlightColor: root.highlightColor
                        headingFontFamily: root.headingFontFamily
                        bodyFontFamily: root.bodyFontFamily
                        onUpdateSelectedMetadataProperty: root.updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue)
                        onSelectedItemLabelChanged: root.selectedItemLabelChanged(label)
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

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Bindings"
                        spacing: 8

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

                            Button {
                                text: "Clear"
                                enabled: root.selectedItem !== null
                                onClicked: root.clearBindingEditorRequested()
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.selectedItem ? ("Target: " + root.selectedItem.nodeLabel) : "Select a component before editing bindings."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            wrapMode: Text.WordWrap
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 6

                            Text {
                                text: "Property"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            ComboBox {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null && root.bindingPropertyOptions.length > 0
                                model: root.bindingPropertyOptions
                                currentIndex: Math.max(0, root.bindingPropertyOptions.indexOf(root.bindingProperty))
                                onActivated: root.bindingPropertyChangedByUser(currentText)
                            }

                            Text {
                                text: "Tag"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            ComboBox {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null && root.projectTagNames().length > 0
                                model: root.projectTagNames()
                                currentIndex: Math.max(0, root.projectTagNames().indexOf(root.bindingTag))
                                onActivated: root.bindingTagChangedByUser(currentText)
                            }

                            Text {
                                text: "sourcePath"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.bindingSourcePath
                                placeholderText: "value"
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.monoFontFamily
                                onTextEdited: root.bindingSourcePathChangedByUser(text)
                            }

                            Text {
                                text: "Fallback"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.bindingFallback
                                placeholderText: "optional"
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                onTextEdited: root.bindingFallbackChangedByUser(text)
                            }

                            Text {
                                text: "transformExpression"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.bindingTransformExpression
                                placeholderText: 'e.g. value === "运行"'
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.monoFontFamily
                                onTextEdited: root.bindingTransformExpressionChangedByUser(text)
                            }

                            Text {
                                text: "Enabled"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            CheckBox {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                checked: root.bindingEnabled
                                onCheckedChanged: root.bindingEnabledChangedByUser(checked)
                            }
                        }

                        Button {
                            Layout.fillWidth: true
                            enabled: root.selectedItem !== null && root.bindingProperty.length > 0 && root.bindingTag.length > 0
                            text: root.bindingFor(root.bindingProperty) ? "Update binding" : "Add binding"
                            onClicked: root.applyBindingRequested()
                        }

                        Text {
                            text: "Existing bindings"
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.bold: true
                            font.family: root.bodyFontFamily
                            visible: root.bindingEntries().length > 0
                        }

                        ListView {
                            id: bindingList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            model: root.bindingEntries()
                            spacing: 6
                            clip: true

                            delegate: Rectangle {
                                id: bindingDelegate
                                required property var modelData

                                width: bindingList.width
                                implicitHeight: 52
                                radius: 8
                                color: root.bindingProperty === bindingDelegate.modelData.propertyName ? root.panelSoftColor : root.panelColor
                                border.width: 1
                                border.color: root.bindingProperty === bindingDelegate.modelData.propertyName ? root.highlightColor : root.borderColor

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 8

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            text: bindingDelegate.modelData.propertyName + " <- " + bindingDelegate.modelData.tag
                                            color: root.inkColor
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: root.bodyFontFamily
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: "sourcePath: " + (bindingDelegate.modelData.sourcePath || "value")
                                            color: root.mutedInkColor
                                            font.pixelSize: 10
                                            font.family: root.monoFontFamily
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Button {
                                        text: "Edit"
                                        onClicked: {
                                            root.bindingPropertyChangedByUser(bindingDelegate.modelData.propertyName)
                                            root.bindingTagChangedByUser(bindingDelegate.modelData.tag)
                                            root.bindingSourcePathChangedByUser(bindingDelegate.modelData.sourcePath || "value")
                                            root.bindingFallbackChangedByUser(bindingDelegate.modelData.fallbackValue || "")
                                            root.bindingTransformExpressionChangedByUser(bindingDelegate.modelData.transformExpression || "")
                                            root.bindingEnabledChangedByUser(bindingDelegate.modelData.enabled !== false)
                                        }
                                    }

                                    Button {
                                        text: "Delete"
                                        onClicked: root.removeBindingRequested(bindingDelegate.modelData.propertyName)
                                    }
                                }
                            }
                        }

                        Text {
                            visible: root.selectedItem !== null && root.bindingEntries().length === 0
                            text: "No bindings on this component yet."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        visible: root.activeTab === "Actions"
                        spacing: 10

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

                            Button {
                                text: "Clear"
                                enabled: root.selectedItem !== null && root.actionTrigger.length > 0
                                onClicked: root.clearActionEditorRequested()
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.selectedItem ? ("Target: " + root.selectedItem.nodeLabel) : "Select a component before editing actions."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            wrapMode: Text.WordWrap
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 6

                            Text {
                                text: "Trigger"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            ComboBox {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null && root.actionTriggerOptions.length > 0
                                model: root.actionTriggerOptions
                                currentIndex: Math.max(0, root.actionTriggerOptions.indexOf(root.actionTrigger))
                                onActivated: root.actionTriggerChangedByUser(currentText)
                            }

                            Text {
                                text: "Action type"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            ComboBox {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                model: ["writeTag", "setProperty", "switchPage"]
                                currentIndex: Math.max(0, ["writeTag", "setProperty", "switchPage"].indexOf(root.actionType))
                                onActivated: root.actionTypeChangedByUser(currentText)
                            }

                            Text {
                                text: root.actionType === "writeTag" ? "Target tag" : "Target component"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                                visible: root.actionType !== "switchPage"
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.actionTarget
                                placeholderText: root.actionType === "writeTag" ? "tag_name" : "component_id"
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.monoFontFamily
                                onTextEdited: root.actionTargetChangedByUser(text)
                                visible: root.actionType !== "switchPage"
                            }

                            Text {
                                text: "Property"
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                                visible: root.actionType === "setProperty"
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.actionProperty
                                placeholderText: "visible, text, value..."
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                onTextEdited: root.actionPropertyChangedByUser(text)
                                visible: root.actionType === "setProperty"
                            }

                            Text {
                                text: root.actionType === "switchPage" ? "Page ID" : (root.actionType === "writeTag" ? "Value" : "Value")
                                color: root.mutedInkColor
                                font.pixelSize: 10
                                font.family: root.bodyFontFamily
                            }

                            TextField {
                                Layout.fillWidth: true
                                enabled: root.selectedItem !== null
                                text: root.actionValue
                                placeholderText: root.actionType === "switchPage" ? "page_1" : "0, true, hello..."
                                color: root.inkColor
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                onTextEdited: root.actionValueChangedByUser(text)
                            }
                        }

                        Button {
                            Layout.fillWidth: true
                            enabled: root.selectedItem !== null && root.actionCanApply
                            text: root.actionFor(root.actionTrigger) ? "Update action" : "Add action"
                            onClicked: root.applyActionRequested()
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: root.selectedItem !== null && !root.actionCanApply
                            text: root.actionValidationHint
                            color: tokens.colorWarning
                            font.pixelSize: 10
                            font.family: root.bodyFontFamily
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            text: "Existing actions"
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.bold: true
                            font.family: root.bodyFontFamily
                            visible: root.actionEntries().length > 0
                        }

                        ListView {
                            id: actionList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            model: root.actionEntries()
                            spacing: 6
                            clip: true

                            delegate: Rectangle {
                                id: actionDelegate
                                required property var modelData

                                width: actionList.width
                                implicitHeight: 52
                                radius: 8
                                color: root.actionTrigger === actionDelegate.modelData.trigger ? root.panelSoftColor : root.panelColor
                                border.width: 1
                                border.color: root.actionTrigger === actionDelegate.modelData.trigger ? root.highlightColor : root.borderColor

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 8

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        Text {
                                            text: actionDelegate.modelData.trigger + " → " + actionDelegate.modelData.type
                                            color: root.inkColor
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: root.bodyFontFamily
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: (actionDelegate.modelData.target ? actionDelegate.modelData.target : "") +
                                                  (actionDelegate.modelData.value ? " = " + actionDelegate.modelData.value : "")
                                            color: root.mutedInkColor
                                            font.pixelSize: 10
                                            font.family: root.monoFontFamily
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Button {
                                        text: "Edit"
                                        onClicked: {
                                            root.actionTriggerChangedByUser(actionDelegate.modelData.trigger)
                                            root.actionTypeChangedByUser(actionDelegate.modelData.type)
                                            root.actionTargetChangedByUser(actionDelegate.modelData.target || "")
                                            root.actionPropertyChangedByUser(actionDelegate.modelData.property || "")
                                            root.actionValueChangedByUser(actionDelegate.modelData.value || "")
                                        }
                                    }

                                    Button {
                                        text: "Delete"
                                        onClicked: root.removeActionRequested(actionDelegate.modelData.trigger)
                                    }
                                }
                            }
                        }

                        Text {
                            visible: root.selectedItem !== null && root.actionEntries().length === 0
                            text: "No actions on this component yet."
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }
    }

    function projectTagNames() {
        const names = []
        for (let i = 0; i < root.projectTags.length; ++i) {
            const tag = root.projectTags[i]
            if (tag && tag.name) {
                names.push(String(tag.name))
            }
        }
        return names
    }

    function bindingFor(propertyName) {
        if (!root.selectedItem || !root.selectedItem.nodeData || !root.selectedItem.nodeData.bindings || !propertyName) {
            return null
        }
        return root.selectedItem.nodeData.bindings[propertyName] || null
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
                sourcePath: bindingValue && bindingValue.sourcePath ? String(bindingValue.sourcePath) : "value",
                fallbackValue: bindingValue && bindingValue.fallbackValue !== undefined ? String(bindingValue.fallbackValue) : "",
                transformExpression: bindingValue && bindingValue.transformExpression !== undefined ? String(bindingValue.transformExpression) : "",
                enabled: bindingValue && bindingValue.enabled !== undefined ? (bindingValue.enabled !== false) : true
            })
        }
        return entries
    }

    readonly property bool actionCanApply: {
        if (!root.selectedItem || root.actionTrigger.length === 0 || root.actionType.length === 0)
            return false
        if (root.actionType === "writeTag" && root.actionTarget.length === 0)
            return false
        if (root.actionType === "setProperty" && (root.actionTarget.length === 0 || root.actionProperty.length === 0))
            return false
        if (root.actionType === "switchPage" && root.actionValue.length === 0)
            return false
        return true
    }

    readonly property string actionValidationHint: {
        if (!root.selectedItem)
            return "Select a component first."
        if (root.actionTrigger.length === 0)
            return "Select a trigger."
        if (root.actionType.length === 0)
            return "Select an action type."
        if (root.actionType === "writeTag" && root.actionTarget.length === 0)
            return "Enter a target tag name."
        if (root.actionType === "setProperty") {
            if (root.actionTarget.length === 0)
                return "Enter a target component ID."
            if (root.actionProperty.length === 0)
                return "Enter a property name."
        }
        if (root.actionType === "switchPage" && root.actionValue.length === 0)
            return "Enter a page ID."
        return ""
    }

    function actionFor(triggerName) {
        if (!root.selectedItem || !root.selectedItem.nodeData || !root.selectedItem.nodeData.actions || !triggerName) {
            return null
        }
        const actions = root.selectedItem.nodeData.actions[triggerName]
        if (Array.isArray(actions)) {
            return actions.length > 0 ? actions[0] : null
        }
        return actions || null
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
