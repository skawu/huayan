pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../theme"

/*!
    \qmltype AlarmConfigDialog
    \brief Dialog for configuring alarm rules for device tags.

    Supports HI (high), HI_HI (high-high), and ROC (rate of change) alarm types.
    Connects to the C++ IAlarmService context property named \c alarmService.
*/

import "../theme" as Theme
Dialog {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Reference to the IAlarmService
    property var alarmService: null

    /// Tag ID to configure (area/device/tag)
    property string tagId: ""

    /// Tag display label
    property string tagLabel: ""

    /// Existing rule ID for editing (empty = new rule)
    property string editRuleId: ""

    /// Dialog title
    property string dialogTitle: editRuleId.length > 0 ? "编辑告警规则" : "新建告警规则"

    // ── Colors ─────────────────────────────────────────────────
    property color bgColor: tokens.colorBgPanel
    property color panelColor: tokens.colorBgPanelAlt
    property color textColor: tokens.colorTextPrimary
    property color mutedTextColor: tokens.colorTextSecondary
    property color accentColor: tokens.colorAccent
    property color borderColor: tokens.colorBorder
    property color inputBgColor: tokens.colorBgPanel
    property color dangerColor: tokens.pageDanger

    // ── Signals ────────────────────────────────────────────────

    /// Emitted when a rule is successfully saved
    signal ruleSaved(string ruleId)

    /// Emitted when a rule is deleted
    signal ruleDeleted(string ruleId)

    // ── Helper functions ───────────────────────────────────────

    /// Map alarm type string to AlarmCondition enum value
    function conditionFromType(typeStr) {
        switch (typeStr) {
            case "HI":    return 0  // GreaterThan
            case "HI_HI": return 2  // GreaterOrEqual
            case "ROC":   return 6  // RateOfChange
            default:      return 0
        }
    }

    /// Map severity string to AlarmPriority enum value
    function priorityFromSeverity(severity) {
        switch (severity) {
            case "warning":  return 0  // Low
            case "critical": return 2  // High
            case "emergency": return 3 // Critical
            default:         return 1  // Medium
        }
    }

    /// Build an AlarmRule JS object from form data
    function buildAlarmRule(ruleId, tag, type, threshold, severity, deadband, desc) {
        return {
            id: ruleId,
            tagName: tag,
            condition: conditionFromType(type),
            threshold: threshold,
            priority: priorityFromSeverity(severity),
            message: desc,
            enabled: true,
            hysteresis: deadband,
            rocThreshold: 0.0,
            rocWindowMs: 1000,
            bitMask: 0
        }
    }

    // ── Dialog Setup ───────────────────────────────────────────

    title: dialogTitle
    modal: true
    standardButtons: Dialog.Close

    width: 480
    height: 460

    x: (parent.width - width) / 2
    y: (parent.height - height) / 2

    background: Rectangle {
        color: root.bgColor
        border.width: 1
        border.color: root.borderColor
        radius: 12
    }

    header: Rectangle {
        width: parent.width
        height: 48
        color: tokens.pageSurfaceDeep
        radius: 12
        radiusBottomLeft: 0
        radiusBottomRight: 0

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: root.dialogTitle
            color: root.textColor
            font.pixelSize: 16
            font.family: "Noto Sans SC"
            font.bold: true
        }

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: root.borderColor
        }
    }

    // ── Main Content ──────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Tag display
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            color: root.panelColor
            radius: 6

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                Text {
                    text: "标签:"
                    color: root.mutedTextColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                }

                Text {
                    Layout.fillWidth: true
                    text: root.tagLabel.length > 0 ? root.tagLabel : root.tagId
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    font.bold: true
                    elide: Text.ElideRight
                }
            }
        }

        // Alarm type selector
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "告警类型:"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 80
            }

            ComboBox {
                id: typeCombo
                Layout.fillWidth: true
                model: [
                    { text: "高限告警 (HI)", value: "HI" },
                    { text: "高高限告警 (HI_HI)", value: "HI_HI" },
                    { text: "变化率告警 (ROC)", value: "ROC" }
                ]
                textRole: "text"
                valueRole: "value"
                currentIndex: 0

                background: Rectangle {
                    color: root.inputBgColor
                    border.width: 1
                    border.color: root.borderColor
                    radius: 6
                }

                contentItem: Text {
                    text: typeCombo.currentValue.text
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                }

                indicator: Rectangle {
                    x: typeCombo.width - width
                    width: 24
                    height: 24
                    anchors.verticalCenter: parent.verticalCenter
                    color: "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "▼"
                        color: root.mutedTextColor
                        font.pixelSize: 8
                    }
                }
            }
        }

        // Threshold value
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "阈值:"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 80
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                color: root.inputBgColor
                border.width: 1
                border.color: root.borderColor
                radius: 6

                TextInput {
                    id: thresholdInput
                    anchors.fill: parent
                    anchors.margins: 8
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    validator: DoubleValidator { bottom: -999999; top: 999999; decimals: 3 }
                    text: "80.0"
                    verticalAlignment: Text.AlignVCenter
                }
            }

            // Unit display
            Text {
                text: typeCombo.currentValue.value === "ROC" ? "/秒" : ""
                color: root.mutedTextColor
                font.pixelSize: 11
                font.family: "Noto Sans SC"
            }
        }

        // ROC interval (only visible for ROC type)
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            visible: typeCombo.currentValue.value === "ROC"

            Text {
                text: "计算间隔(秒):"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 100
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                color: root.inputBgColor
                border.width: 1
                border.color: root.borderColor
                radius: 6

                TextInput {
                    id: rocIntervalInput
                    anchors.fill: parent
                    anchors.margins: 8
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    validator: IntValidator { bottom: 1; top: 3600 }
                    text: "10"
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Deadband / hysteresis
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "死区:"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 80
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                color: root.inputBgColor
                border.width: 1
                border.color: root.borderColor
                radius: 6

                TextInput {
                    id: deadbandInput
                    anchors.fill: parent
                    anchors.margins: 8
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    validator: DoubleValidator { bottom: 0; top: 999999; decimals: 3 }
                    text: "0.0"
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Text {
                text: "(防抖动)"
                color: root.mutedTextColor
                font.pixelSize: 10
                font.family: "Noto Sans SC"
            }
        }

        // Severity
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "严重级别:"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 80
            }

            ComboBox {
                id: severityCombo
                Layout.fillWidth: true
                model: [
                    { text: "警告 (Warning)", value: "warning" },
                    { text: "危险 (Critical)", value: "critical" },
                    { text: "紧急 (Emergency)", value: "emergency" }
                ]
                textRole: "text"
                valueRole: "value"
                currentIndex: 0

                background: Rectangle {
                    color: root.inputBgColor
                    border.width: 1
                    border.color: root.borderColor
                    radius: 6
                }

                contentItem: Text {
                    text: severityCombo.currentValue.text
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                }

                indicator: Rectangle {
                    x: severityCombo.width - width
                    width: 24
                    height: 24
                    anchors.verticalCenter: parent.verticalCenter
                    color: "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "▼"
                        color: root.mutedTextColor
                        font.pixelSize: 8
                    }
                }
            }
        }

        // Description
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "描述:"
                color: root.mutedTextColor
                font.pixelSize: 12
                font.family: "Noto Sans SC"
                Layout.preferredWidth: 80
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                color: root.inputBgColor
                border.width: 1
                border.color: root.borderColor
                radius: 6

                TextInput {
                    id: descInput
                    anchors.fill: parent
                    anchors.margins: 8
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    text: root.editRuleId.length > 0 ? "编辑告警规则" : "新建告警规则"
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Spacer
        Item { Layout.fillHeight: true }

        // Action buttons
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Delete button (only for existing rules)
            Rectangle {
                id: deleteBtn
                Layout.preferredWidth: 80
                Layout.preferredHeight: 36
                radius: 6
                color: tokens.pageDanger
                visible: root.editRuleId.length > 0

                Text {
                    anchors.centerIn: parent
                    text: "删除规则"
                    color: "white"
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    font.bold: true
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (alarmService && root.editRuleId.length > 0) {
                            alarmService.removeAlarmRule(root.editRuleId)
                            root.ruleDeleted(root.editRuleId)
                            root.close()
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            // Cancel button
            Rectangle {
                Layout.preferredWidth: 80
                Layout.preferredHeight: 36
                radius: 6
                color: tokens.colorBorder

                Text {
                    anchors.centerIn: parent
                    text: "取消"
                    color: root.textColor
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.close()
                }
            }

            // Save button
            Rectangle {
                Layout.preferredWidth: 100
                Layout.preferredHeight: 36
                radius: 6
                color: root.accentColor

                Text {
                    anchors.centerIn: parent
                    text: root.editRuleId.length > 0 ? "保存修改" : "创建规则"
                    color: "white"
                    font.pixelSize: 12
                    font.family: "Noto Sans SC"
                    font.bold: true
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        var type = typeCombo.currentValue.value
                        var threshold = parseFloat(thresholdInput.text) || 0
                        var severity = severityCombo.currentValue.value
                        var deadband = parseFloat(deadbandInput.text) || 0
                        var desc = descInput.text.length > 0 ? descInput.text : ("Alarm: " + root.tagId)

                        if (!alarmService) {
                            console.warn("AlarmConfigDialog: no alarmService")
                            return
                        }

                        var ruleId = ""
                        if (root.editRuleId.length > 0) {
                            // Update existing rule: remove old, add new
                            alarmService.removeAlarmRule(root.editRuleId)
                            ruleId = root.editRuleId
                        } else {
                            // Generate a new rule ID
                            ruleId = "rule_" + Date.now() + "_" + Math.random().toString(36).substr(2, 6)
                        }

                        var ruleObj = buildAlarmRule(ruleId, root.tagId, type, threshold,
                                                     severity, deadband, desc)
                        alarmService.addAlarmRule(ruleObj)

                        if (ruleId && ruleId.length > 0) {
                            root.ruleSaved(ruleId)
                            root.close()
                        }
                    }
                }
            }
        }
    }

    // ── Load data for editing ──────────────────────────────────
    onEditRuleIdChanged: {
        if (editRuleId.length > 0 && alarmService) {
            var rules = alarmService.alarmRules()
            for (var i = 0; i < rules.length; i++) {
                if (rules[i].id === editRuleId) {
                    // Map condition enum to type string
                    var condType = "HI"
                    if (rules[i].condition === 2) condType = "HI_HI"       // GreaterOrEqual
                    else if (rules[i].condition === 6) condType = "ROC"    // RateOfChange
                    else if (rules[i].condition === 0) condType = "HI"     // GreaterThan

                    for (var j = 0; j < typeCombo.model.length; j++) {
                        if (typeCombo.model[j].value === condType) {
                            typeCombo.currentIndex = j
                            break
                        }
                    }
                    thresholdInput.text = String(rules[i].threshold || 0)
                    deadbandInput.text = String(rules[i].hysteresis || 0)
                    descInput.text = rules[i].message || ""
                    rocIntervalInput.text = String(Math.round((rules[i].rocWindowMs || 1000) / 1000))

                    // Map priority enum to severity
                    var sev = "warning"
                    if (rules[i].priority === 3) sev = "emergency"  // Critical
                    else if (rules[i].priority === 2) sev = "critical" // High

                    for (var k = 0; k < severityCombo.model.length; k++) {
                        if (severityCombo.model[k].value === sev) {
                            severityCombo.currentIndex = k
                            break
                        }
                    }
                    break
                }
            }
        }
    }
}
