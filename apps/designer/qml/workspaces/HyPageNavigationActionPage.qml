pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// Independent, limited action workspace. All editable actions are actual
// declared switchPage operations on a page-qualified authoritative item.
Rectangle {
    id: root
    objectName: "pageNavigationActionWorkspace"
    color: HyTokens.surfacePanel
    property var shellRoot: null
    readonly property var controller: typeof projectDocumentController === "undefined"
        ? null : projectDocumentController
    readonly property var project: controller && controller.hasEditingSession
        ? (controller.editingDocument.project || {}) : ({})
    readonly property string projectId: String(project.projectId || "")
    readonly property string projectPath: shellRoot ? String(shellRoot.currentProjectFilePath || "") : ""
    readonly property string projectKey: JSON.stringify([projectId, projectPath])
    readonly property int revision: controller ? controller.editingRevision : -1
    readonly property bool projectReady: !!(shellRoot && shellRoot.projectReady && controller
        && controller.hasEditingSession && projectId && projectPath
        && String((shellRoot.currentProject || {}).projectId || "") === projectId)
    property string sourcePageId: ""
    property string sourceObjectId: ""
    property var actionContext: ({})
    property string actionPath: ""
    property string actionTrigger: ""
    property string actionValue: ""
    property string actionStatus: ""
    readonly property var actionTriggerOptions: root.nativeArray(actionContext.triggers)
    readonly property var actionPageChoices: root.nativeArray(actionContext.pages)
    readonly property var actionList: root.nativeArray(actionContext.entries)
    readonly property bool actionCanCommit: root.projectReady && root.actionPath === root.projectPath
        && actionContext.projectId === root.projectId && actionContext.revision === root.revision
        && actionContext.ownerPageId === root.sourcePageId && actionContext.objectId === root.sourceObjectId
        && actionContext.editableDocument !== false
        && actionTriggerOptions.indexOf(actionTrigger) >= 0
        && !actionList.some(a => a.trigger === root.actionTrigger && !a.editable)
        && actionPageChoices.some(p => p.id === root.actionValue)

    function nativeArray(rows) {
        const result = []
        for (let i = 0; rows && i < rows.length; ++i) result.push(rows[i])
        return result
    }
    function choices(rows, labeler) {
        const valid = root.nativeArray(rows).filter(r => r && r.id)
        return valid.filter(r => valid.filter(v => String(v.id) === String(r.id)).length === 1).map(r => {
            const label = labeler(r)
            const ambiguousLabel = valid.filter(v => labeler(v) === label).length > 1
            return {id: String(r.id), label: ambiguousLabel ? label + " · " + r.id : label}
        })
    }
    readonly property var sourcePageChoices: root.projectReady
        ? root.choices(root.project.pages || [], p => String(p.title || p.id)) : []
    readonly property var sourceObjectChoices: {
        if (!root.projectReady || !root.sourcePageChoices.some(p => p.id === root.sourcePageId)) return []
        const p = root.nativeArray(root.project.pages).find(x => String(x.id) === root.sourcePageId)
        return root.choices(p ? p.items || [] : [], item => String(item.label
            || ((item.properties || {}).title) || item.id) + " · " + String(item.type || "图元"))
    }
    readonly property var triggerChoices: root.actionTriggerOptions.map(t => ({id: t,
        label: ({actionTriggered: "触发动作", clicked: "点击", doubleClicked: "双击", pressed: "按下", released: "释放"})[t] || t}))

    function currentActionContext() {
        if (!root.projectReady || !root.sourcePageId || !root.sourceObjectId
                || typeof controller.editingPageActionContextInPage !== "function") return ({})
        return controller.editingPageActionContextInPage(root.projectId, root.sourcePageId, root.sourceObjectId) || ({})
    }
    function refreshActionContext() {
        if (!root.sourcePageChoices.some(p => p.id === root.sourcePageId)) root.sourcePageId = ""
        if (!root.sourceObjectChoices.some(p => p.id === root.sourceObjectId)) root.sourceObjectId = ""
        root.actionTrigger = ""
        root.actionValue = ""
        root.actionStatus = ""
        root.actionContext = root.currentActionContext()
        root.actionPath = root.projectPath
        root.syncInspector()
    }
    function syncInspector() {
        const shell = root.shellRoot
        if (!shell || typeof shell.setContextSelection !== "function") return
        const owner = root.sourcePageChoices.find(p => p.id === root.sourcePageId)
        const widget = root.sourceObjectChoices.find(o => o.id === root.sourceObjectId)
        if (!owner || !widget || !root.actionContext.objectId) {
            if (typeof shell.clearContextSelection === "function") shell.clearContextSelection()
            return
        }
        shell.setContextSelection("动作配置来源", [{label: "画面", value: owner.label},
            {label: "图元", value: widget.label}, {label: "可配置动作", value: "页面跳转"}])
    }
    function selectActionTrigger(trigger) {
        if (root.actionTriggerOptions.indexOf(trigger) < 0) return
        root.actionTrigger = trigger
        const row = root.actionList.find(a => a.trigger === trigger && a.editable)
        const blocked = root.actionList.some(a => a.trigger === trigger && !a.editable)
        root.actionValue = row ? String(row.pageId || "") : ""
        root.actionStatus = root.actionContext.editableDocument === false ? "动作数据格式无效，拒绝编辑。"
            : blocked ? "该触发器已有只读、停用或组合动作，不可覆盖。"
            : row && !row.valid ? "原目标不存在，请重新选择。" : ""
    }
    function pageLabel(id) {
        const p = root.actionPageChoices.find(x => x.id === id)
        return p ? p.label : "目标不存在 · " + id
    }
    function applyPageAction(trigger, target, remove) {
        const context = root.actionContext
        const live = root.currentActionContext()
        if (!root.projectReady || root.actionPath !== root.projectPath || !context.projectId
                || context.projectId !== live.projectId || context.ownerPageId !== live.ownerPageId
                || context.objectId !== live.objectId || context.revision !== live.revision) {
            root.refreshActionContext()
            root.actionStatus = "工程、画面或图元已变化，请重新选择。"
            return false
        }
        if (!controller.editPageNavigationActionInPage(context.projectId, context.ownerPageId,
                context.objectId, trigger, target, remove, context.revision)) {
            root.actionStatus = controller.lastError || "页面跳转编辑失败"
            return false
        }
        root.shellRoot.projectDirty = true
        root.refreshActionContext()
        root.actionStatus = remove ? "已移除页面跳转，保存工程后生效。" : "已配置页面跳转，保存工程后生效。"
        return true
    }
    onProjectKeyChanged: { root.sourcePageId = ""; root.sourceObjectId = ""; root.refreshActionContext() }
    onProjectReadyChanged: root.refreshActionContext()
    onSourcePageIdChanged: { root.sourceObjectId = ""; root.refreshActionContext() }
    onSourceObjectIdChanged: root.refreshActionContext()
    Connections {
        target: root.controller
        function onEditingDocumentChanged() { root.refreshActionContext() }
    }
    Component.onCompleted: root.refreshActionContext()

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: scroll.availableWidth
            spacing: HyTokens.spaceMd
            Label {
                Layout.fillWidth: true
                text: "页面跳转动作"
                font.pixelSize: HyTokens.fontSizeBody
                font.bold: true
                color: HyTokens.textPrimary
            }
            Label {
                objectName: "pageActionScopeNotice"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "仅配置当前工程的画面跳转。业务逻辑节点、复合交互与现场控制动作尚未开放。"
                color: HyTokens.textSecondary
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: sourceContent.implicitHeight + 2 * HyTokens.spaceMd
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanelAlt
                border.color: HyTokens.borderSubtle
                ColumnLayout {
                    id: sourceContent
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm
                    Label { text: "来源画面与图元"; font.bold: true; color: HyTokens.textPrimary }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: width < 480 ? 1 : 2
                        columnSpacing: HyTokens.spaceSm
                        rowSpacing: HyTokens.spaceXs
                        Label { text: "来源画面"; color: HyTokens.textSecondary }
                        ComboBox {
                            objectName: "pageActionSourcePage"
                            Accessible.name: "来源画面"
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            model: root.sourcePageChoices; textRole: "label"; valueRole: "id"
                            currentIndex: root.sourcePageChoices.findIndex(p => p.id === root.sourcePageId)
                            displayText: currentIndex < 0 ? "请选择来源画面" : currentText
                            enabled: root.projectReady && model.length > 0
                            onActivated: root.sourcePageId = String(currentValue)
                        }
                        Label { text: "来源图元"; color: HyTokens.textSecondary }
                        ComboBox {
                            objectName: "pageActionSourceObject"
                            Accessible.name: "来源图元"
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            model: root.sourceObjectChoices; textRole: "label"; valueRole: "id"
                            currentIndex: root.sourceObjectChoices.findIndex(p => p.id === root.sourceObjectId)
                            displayText: currentIndex < 0 ? "请选择来源图元" : currentText
                            enabled: root.projectReady && model.length > 0
                            onActivated: root.sourceObjectId = String(currentValue)
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: !root.projectReady ? "请先打开真实工程。" : !root.sourceObjectId ? "请选择实际出现于来源画面的图元。"
                            : !root.actionContext.objectId ? "图元归属无效或不唯一。"
                            : root.actionTriggerOptions.length === 0 ? "所选图元没有已声明的页面跳转触发器。" : "当前工程和画面归属已核对。"
                        color: HyTokens.textSecondary
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: editContent.implicitHeight + 2 * HyTokens.spaceMd
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanelAlt
                border.color: HyTokens.borderSubtle
                ColumnLayout {
                    id: editContent
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm
                    Label { text: "触发与目标"; font.bold: true; color: HyTokens.textPrimary }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: width < 480 ? 1 : 2
                        columnSpacing: HyTokens.spaceSm
                        rowSpacing: HyTokens.spaceXs
                        Label { text: "触发器"; color: HyTokens.textSecondary }
                        ComboBox {
                            objectName: "pageActionTrigger"
                            Accessible.name: "页面跳转触发器"
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            model: root.triggerChoices; textRole: "label"; valueRole: "id"
                            enabled: model.length > 0
                            currentIndex: root.actionTriggerOptions.indexOf(root.actionTrigger)
                            displayText: currentIndex < 0 ? "请选择触发器" : currentText
                            onActivated: root.selectActionTrigger(String(currentValue))
                        }
                        Label { text: "目标画面"; color: HyTokens.textSecondary }
                        ComboBox {
                            objectName: "pageActionTarget"
                            Accessible.name: "页面跳转目标"
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            model: root.actionPageChoices; textRole: "label"; valueRole: "id"
                            enabled: root.actionTriggerOptions.indexOf(root.actionTrigger) >= 0
                            currentIndex: root.actionPageChoices.findIndex(p => p.id === root.actionValue)
                            displayText: currentIndex < 0 ? "请选择目标画面" : currentText
                            onActivated: root.actionValue = String(currentValue)
                        }
                    }
                    Button {
                        objectName: "pageActionApply"
                        Layout.fillWidth: true
                        text: "应用页面跳转"
                        enabled: root.actionCanCommit
                        onClicked: root.applyPageAction(root.actionTrigger, root.actionValue, false)
                    }
                    Label {
                        objectName: "pageActionFeedback"
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: root.actionStatus || "页面跳转保存工程后生效。"
                        color: HyTokens.textSecondary
                    }
                }
            }
            Label { text: "当前图元动作"; font.bold: true; color: HyTokens.textPrimary }
            Label {
                visible: root.actionList.length === 0
                Layout.fillWidth: true
                text: "尚无动作配置。"
                color: HyTokens.textSecondary
            }
            Repeater {
                model: root.actionList
                delegate: Rectangle {
                    id: actionRow
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: entryContent.implicitHeight + 2 * HyTokens.spaceSm
                    color: HyTokens.surfacePanelAlt
                    border.color: HyTokens.borderSubtle
                    radius: HyTokens.radiusSm
                    ColumnLayout {
                        id: entryContent
                        anchors.fill: parent
                        anchors.margins: HyTokens.spaceSm
                        spacing: HyTokens.spaceXs
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: actionRow.modelData.trigger + " → " + actionRow.modelData.type
                                + (actionRow.modelData.editable ? "" : " · 只读")
                            color: HyTokens.textPrimary
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: actionRow.modelData.pageId ? root.pageLabel(actionRow.modelData.pageId) : "无页面目标"
                            color: actionRow.modelData.valid ? HyTokens.textSecondary : HyTokens.stateWarning
                        }
                        RowLayout {
                            visible: !!actionRow.modelData.editable
                            Layout.fillWidth: true
                            Button { text: "编辑"; onClicked: root.selectActionTrigger(actionRow.modelData.trigger) }
                            Button { text: "移除"; onClicked: root.applyPageAction(actionRow.modelData.trigger, "", true) }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }
            }
        }
    }
}
