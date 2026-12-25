pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    property bool simulationPreviewEnabled: false
    property var shellRoot: null
    readonly property var controller: typeof projectDocumentController === "undefined"
        ? null : projectDocumentController
    readonly property var project: controller ? (controller.editingDocument.project || {}) : ({})
    readonly property int revision: controller ? controller.editingRevision : -1
    readonly property var rules: shellRoot ? shellRoot.asNativeArray(project.alarmRules).filter(r => r && typeof r === "object") : []
    readonly property var numericTags: (shellRoot ? shellRoot.asNativeArray(project.tags) : []).filter(t =>
        t && (t.dataType === "double" || t.dataType === "int")).map(t => String(t.name || ""))
    readonly property var symbols: [">", "<", ">=", "<=", "==", "!="]
    readonly property string projectKey: String(project.projectId || "") + "|" + String(shellRoot ? shellRoot.currentProjectFilePath : "")
    property bool initialized: false
    property string selectedRuleId: ""
    property int formRevision: -1
    property var result: ({})
    property string editError: ""
    readonly property var selectedRule: rules.find(r => String(r.id || "") === selectedRuleId)
    readonly property bool formMatchesRule: !!selectedRule
        && tagPicker.currentText === String(selectedRule.tagName || "")
        && comparison.currentText === String(selectedRule.condition || "")
        && threshold.text === String(selectedRule.threshold ?? "")
    color: HyTokens.surfacePanelLight

    function resetForm() {
        selectedRuleId = ""
        formRevision = revision
        tagPicker.currentIndex = -1
        comparison.currentIndex = 0
        threshold.text = ""
        sample.text = ""
        result = ({})
        editError = ""
    }

    function selectRule(rule) {
        selectedRuleId = String(rule.id || "")
        formRevision = revision
        tagPicker.currentIndex = numericTags.indexOf(String(rule.tagName || ""))
        comparison.currentIndex = symbols.indexOf(String(rule.condition || ""))
        threshold.text = rule.threshold === null || rule.threshold === undefined ? "" : String(rule.threshold)
        sample.text = ""
        result = ({})
        editError = ""
    }

    onRevisionChanged: {
        result = ({})
        if (selectedRuleId !== "" && !rules.some(r => String(r.id) === selectedRuleId))
            resetForm()
    }
    onProjectKeyChanged: if (root.initialized) root.resetForm()
    onProjectChanged: result = ({})
    onSimulationPreviewEnabledChanged: if (!simulationPreviewEnabled) result = ({})
    Component.onCompleted: { initialized = true; resetForm() }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: root.width - 36
            x: 18
            spacing: 14

            Label {
                text: "基础告警条件"
                font.pixelSize: 24
                color: HyTokens.textPrimary
            }
            Label {
                Layout.fillWidth: true
                text: "选择工程中的数值点位，配置比较条件。试算只使用手工输入，明确不连接现场、不产生告警事件或设备动作。试算结果不是运行状态。"
                wrapMode: Text.WordWrap
                color: HyTokens.textSecondary
            }
            RowLayout {
                id: ruleEditorRow
                Layout.fillWidth: true
                Layout.preferredHeight: 426
                spacing: 18
                readonly property real ruleListWidth: Math.min(330, Math.max(0, Math.floor((root.width - 36 - spacing) * 0.42)))
                ColumnLayout {
                    // Keep the rules list proportionate: a narrow work area
                    // must leave sufficient width for the condition editor.
                    Layout.minimumWidth: 0
                    Layout.preferredWidth: ruleEditorRow.ruleListWidth
                    Layout.maximumWidth: ruleEditorRow.ruleListWidth
                    Layout.fillHeight: true
                    Label { text: "工程规则（" + root.rules.length + "）"; font.bold: true }
                    Button {
                        objectName: "alarmConditionNew"
                        text: "新建条件"
                        enabled: !!root.controller && root.controller.hasEditingSession
                        onClicked: root.resetForm()
                    }
                    ListView {
                        objectName: "alarmConditionRules"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: root.rules
                        delegate: ItemDelegate {
                            required property var modelData
                            width: ListView.view.width
                            text: String(modelData.tagName || "未配置点位") + " "
                                  + String(modelData.condition || "?") + " "
                                  + String(modelData.threshold ?? "—")
                                  + (modelData.enabled === false ? "（停用）" : "")
                            highlighted: String(modelData.id || "") === root.selectedRuleId
                            onClicked: root.selectRule(modelData)
                        }
                        ScrollBar.vertical: ScrollBar {}
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Label { text: root.selectedRuleId ? "编辑已选规则" : "配置新规则"; font.bold: true }
                    Label { text: "数值点位" }
                    ComboBox {
                        id: tagPicker
                        objectName: "alarmConditionTag"
                        Layout.fillWidth: true
                        model: root.numericTags
                        onActivated: root.result = ({})
                    }
                    Label { text: "比较条件" }
                    ComboBox {
                        id: comparison
                        objectName: "alarmConditionOperator"
                        Layout.fillWidth: true
                        model: root.symbols
                        onActivated: root.result = ({})
                    }
                    Label { text: "阈值" }
                    TextField {
                        id: threshold
                        objectName: "alarmConditionThreshold"
                        Layout.fillWidth: true
                        placeholderText: "输入有限数值，例如 10.5"
                        onTextEdited: root.result = ({})
                    }
                    Button {
                        objectName: "alarmConditionSave"
                        text: "应用到工程"
                        enabled: !!root.shellRoot && !!root.controller && root.controller.hasEditingSession
                            && tagPicker.currentIndex >= 0 && comparison.currentIndex >= 0
                            && threshold.text.trim().length > 0 && root.formRevision === root.revision
                        onClicked: {
                            const saved = root.shellRoot.saveProjectAlarmCondition(root.selectedRuleId,
                                tagPicker.currentText, comparison.currentText, threshold.text, root.formRevision)
                            if (saved && saved.id) root.selectRule(saved)
                            else root.editError = root.controller.lastError || "无法应用规则"
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.formRevision !== root.revision
                            ? "工程修订已变化，请重新选择规则或新建条件。" : root.editError
                        visible: text.length > 0
                        color: HyTokens.stateCriticalRed
                        wrapMode: Text.WordWrap
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 222
                radius: 6
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtleLight
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    Label { text: "离线条件试算（当前已应用规则）"; font.bold: true }
                    Label {
                        Layout.fillWidth: true
                        text: "空值、无效类型或不可用规则 → 未知，绝不等同条件不满足。试算不保存样本。"
                        wrapMode: Text.WordWrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        TextField {
                            id: sample
                            objectName: "alarmConditionSample"
                            Layout.fillWidth: true
                            placeholderText: "人工样本，可留空检查未知结果"
                            onTextEdited: root.result = ({})
                        }
                        Button {
                            objectName: "alarmConditionTrial"
                            text: "试算"
                            enabled: root.simulationPreviewEnabled && root.formMatchesRule
                                && root.formRevision === root.revision
                            onClicked: root.result = root.controller.trialEditingAlarmCondition(
                                root.selectedRuleId, sample.text, root.formRevision)
                        }
                    }
                    Label {
                        objectName: "alarmConditionResult"
                        Layout.fillWidth: true
                        text: !root.simulationPreviewEnabled ? "隔离模拟功能已禁用"
                            : !root.result.state ? "未试算"
                            : (root.result.state === "true" ? "条件满足"
                               : root.result.state === "false" ? "条件不满足" : "未知")
                              + " · " + (root.result.reason || "")
                              + " · 工程修订 r" + root.result.revision
                              + " · " + (root.result.tagName || "") + " "
                              + (root.result.condition || "") + " " + (root.result.threshold ?? "—")
                              + " · 样本 " + (root.result.sampleText || "（缺失）")
                        color: root.result.state === "unknown" ? HyTokens.stateCriticalRed : HyTokens.textPrimary
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
