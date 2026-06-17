pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../theme/HyDesignTokens.qml"

/*!
    \qmltype AlarmConfigDialog
    \brief Dialog for configuring alarm rules for device tags.

    Supports HI (high), HI_HI (high-high), and ROC (rate of change) alarm types.
    Connects to the C++ AlarmManager context property.
*/

Dialog {
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Reference to the AlarmManager
    property var alarmManager: null

    /// Tag ID to configure (area/device/tag)
    property string tagId: ""

    /// Tag display label
    property string tagLabel: ""

    /// Existing rule ID for editing (empty = new rule)
    property string editRuleId: ""

    /// Dialog title
    property string dialogTitle: editRuleId.length > 0 ? "编辑告警规则" : "新建告警规则"

    // ── Colors ─────────────────────────────────────────────────
    property color bgColor: "#16213E"
    property color panelColor: "#0F3460"
    property color textColor: "#E0E0E0"
    property color mutedTextColor: "#9E9E9E"
    property color accentColor: "#2196F3"
    property color borderColor: "#2A3A55"
    property color inputBgColor: "#0A1F3A"
    property color dangerColor: "#F44336"

    // ── Signals ────────────────────────────────────────────────

    /// Emitted when a rule is successfully saved
    signal ruleSaved(string ruleId)

    /// Emitted when a rule is deleted
    signal ruleDeleted(string ruleId)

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
        color: "#0A1628"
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
                color: "#B71C1C"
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
                        if (alarmManager && root.editRuleId.length > 0) {
                            alarmManager.removeRule(root.editRuleId)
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
                color: "#37474F"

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

                        if (!alarmManager) {
                            console.warn("AlarmConfigDialog: no alarmManager")
                            return
                        }

                        var ruleId = ""
                        if (root.editRuleId.length > 0) {
                            // Update existing rule
                            alarmManager.updateRule(root.editRuleId, root.tagId,
                                                     type, threshold, desc, severity, deadband)
                            ruleId = root.editRuleId
                        } else {
                            // Create new rule
                            ruleId = alarmManager.addRule(root.tagId, type,
                                                           threshold, desc, severity, deadband)
                        }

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
        if (editRuleId.length > 0 && alarmManager) {
            var rules = alarmManager.allRules
            for (var i = 0; i < rules.length; i++) {
                if (rules[i].id === editRuleId) {
                    // Set form values from existing rule
                    for (var j = 0; j < typeCombo.model.length; j++) {
                        if (typeCombo.model[j].value === rules[i].type) {
                            typeCombo.currentIndex = j
                            break
                        }
                    }
                    thresholdInput.text = String(rules[i].threshold || 0)
                    deadbandInput.text = String(rules[i].deadband || 0)
                    descInput.text = rules[i].description || ""
                    rocIntervalInput.text = String(rules[i].rocInterval || 10)

                    for (var k = 0; k < severityCombo.model.length; k++) {
                        if (severityCombo.model[k].value === rules[i].severity) {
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
