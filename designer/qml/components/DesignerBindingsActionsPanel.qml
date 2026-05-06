pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../shared/qml/theme" as SharedTokens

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

    ListModel {
        id: bindingsDataFlowModel

        Component.onCompleted: {
            append({ tag: "temperature", property: "text", status: "active", currentValue: "23.5", unit: "°C" })
            append({ tag: "motor_status", property: "visible", status: "active", currentValue: "1", unit: "" })
            append({ tag: "valve_position", property: "opacity", status: "warning", currentValue: "67.2", unit: "%" })
        }
    }

    Timer {
        id: bindingsMockTimer
        interval: 1000
        running: true
        repeat: true

        onTriggered: {
            if (bindingsDataFlowModel.count === 0) return
            var idx = Math.floor(Math.random() * bindingsDataFlowModel.count)
            var entry = bindingsDataFlowModel.get(idx)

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

            bindingsDataFlowModel.setProperty(idx, "currentValue", newValue)
            bindingsDataFlowModel.setProperty(idx, "status", newStatus)
        }
    }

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
            implicitHeight: 210

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: tokens.spaceMd
                spacing: tokens.spaceXs

                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "Data Flow"
                        color: root.inkColor
                        font.pixelSize: tokens.fontSm
                        font.bold: true
                        font.family: root.headingFontFamily
                    }

                    Rectangle { Layout.fillWidth: true; color: "transparent" }

                    RowLayout {
                        spacing: 4

                        Rectangle {
                            implicitWidth: 10
                            implicitHeight: 10
                            radius: 5
                            color: "#22c55e"
                        }

                        Text {
                            text: "Live"
                            color: "#22c55e"
                            font.pixelSize: tokens.fontXs
                            font.family: root.bodyFontFamily
                        }
                    }

                    Button {
                        text: "Add +"
                        enabled: root.selectedItem !== null
                        onClicked: {
                            var newTag = "tag_" + (bindingsDataFlowModel.count + 1)
                            bindingsDataFlowModel.append({
                                tag: newTag,
                                property: "value",
                                status: "active",
                                currentValue: (Math.random() * 100).toFixed(1),
                                unit: "%"
                            })
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 18
                        radius: 4
                        color: root.panelAltColor

                        Text {
                            anchors.centerIn: parent
                            text: "SOURCE"
                            color: root.mutedInkColor
                            font.pixelSize: tokens.fontXs
                            font.bold: true
                        }
                    }

                    Rectangle {
                        implicitWidth: 24
                        implicitHeight: 18
                        radius: 4
                        color: "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: "►"
                            color: root.mutedInkColor
                            font.pixelSize: tokens.fontXs
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 18
                        radius: 4
                        color: root.panelAltColor

                        Text {
                            anchors.centerIn: parent
                            text: "TARGET"
                            color: root.mutedInkColor
                            font.pixelSize: tokens.fontXs
                            font.bold: true
                        }
                    }
                }

                ListView {
                    id: bindingDataFlowList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: bindingsDataFlowModel
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        width: bindingDataFlowList.width
                        implicitHeight: 38
                        radius: tokens.radiusSm
                        color: root.panelAltColor
                        border.width: tokens.borderThin
                        border.color: statusColor
                        opacity: model.status === "disabled" ? 0.5 : 1.0

                        property string statusColor: model.status === "active" ? "#22c55e" :
                                                    (model.status === "warning" ? "#f59e0b" : "#6b7280")

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 6

                            Rectangle {
                                implicitWidth: 6
                                implicitHeight: 6
                                radius: 3
                                color: parent.parent.statusColor
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 90
                                spacing: 0

                                Text {
                                    text: model.tag
                                    color: model.status === "disabled" ? root.mutedInkColor : "#93c5fd"
                                    font.pixelSize: tokens.fontXs
                                    font.bold: true
                                }

                                Text {
                                    text: model.currentValue + " " + model.unit
                                    color: model.status === "active" ? "#22c55e" :
                                           (model.status === "warning" ? "#f59e0b" : root.mutedInkColor)
                                    font.pixelSize: tokens.fontXs - 1
                                    font.family: root.bodyFontFamily
                                }
                            }

                            Text {
                                text: "────►"
                                color: model.status === "active" ? "#22c55e" :
                                       (model.status === "warning" ? "#f59e0b" : "#4a5568")
                                font.pixelSize: tokens.fontXs
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 70
                                spacing: 0

                                Text {
                                    text: model.property
                                    color: model.status === "disabled" ? root.mutedInkColor : "#86efac"
                                    font.pixelSize: tokens.fontXs
                                    font.bold: true
                                }
                            }

                            ToolButton {
                                text: "×"
                                onClicked: bindingsDataFlowModel.remove(index)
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

                Label {
                    visible: bindingsDataFlowModel.count === 0
                    text: "No data flows yet. Click \"Add +\" to create one."
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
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
