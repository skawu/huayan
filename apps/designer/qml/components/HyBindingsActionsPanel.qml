pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root

    // #1177 配色收敛：本组件原先直接引用 Runtime 深色令牌层
    // HySharedDesignTokens 的深色层，与已冻结的浅色 DesignSystem 割裂。
    // Runtime 主令牌层不可改（D107-b=A 已接受其视觉变化，且被多处消费），
    // 因此在组件内做一层浅色门面：保留既有键名，值全部来自唯一事实源 HyTokens。
    property var tokens: ({
        colorBgPanel: HyTokens.surfacePanel,
        colorBgPanelAlt: HyTokens.surfacePanelAlt,
        colorBorder: HyTokens.borderSubtle,
        colorTextPrimary: HyTokens.textPrimary,
        colorTextSecondary: HyTokens.textSecondary,
        colorAccent: HyTokens.brandPrimary,
        onAccentText: HyTokens.textOnAccent,
        pageTextMuted: HyTokens.textSecondary,
        spaceXs: HyTokens.spaceXs,
        spaceSm: HyTokens.spaceSm,
        spaceMd: HyTokens.spaceMd,
        radiusSm: HyTokens.radiusSm,
        radiusMd: HyTokens.radiusMd,
        radiusLg: HyTokens.radiusLg,
        fontXs: HyTokens.fontSizeCaption,
        fontSm: HyTokens.fontSizeControl,
        fontMd: HyTokens.fontSizeBody,
        borderThin: HyTokens.borderWidthDefault
    })
    property var selectedComponentMetadata: ({})
    // #1177 阶段 D：宿主壳引用（HyDesignerShell）。绑定编辑器经它读写共享存储
    // objectBindings / selectedObjectId / selectedObjectBindableProperties，
    // 并调用 bindTagToSelectedObject / unbindTagFromSelectedObject 持久化绑定。
    property var hostShell: null
    // 实际选中对象由宿主注入，不以演示节点填补缺失工程数据。
    property var selectedItem: null
    readonly property bool actionEditingAvailable: !hostShell && !!selectedItem
    readonly property var bindingTarget: hostShell ? hostShell.bindingEditorTarget : null
    readonly property string bindingTargetKey: bindingTarget ? bindingTarget.key : ""
    readonly property string bindingWidgetId: bindingTarget ? bindingTarget.widgetId : ""
    property var bindingPropertyOptions: bindingTarget ? (hostShell.bindingEditorProperties || []) : []
    property bool hasSelectedObject: !!bindingTarget
    readonly property bool bindingPropertyValid: root.hasSelectedObject
        && root.bindingPropertyOptions.indexOf(root.bindingProperty) >= 0
    readonly property bool bindingTagValid: root.hasSelectedObject && root.bindingTag.length > 0
        && (root.projectTags || []).some(function (tag) { return root.tagNameOf(tag) === root.bindingTag })
    readonly property bool bindingCommitReady: root.bindingPropertyValid && root.bindingTagValid
    function propertyReadingName(id) {
        return root.hostShell ? root.hostShell.bindingPropertyReadingName(id) : String(id || "")
    }
    readonly property var committedSource: root.hostShell && root.bindingTarget && root.bindingProperty.length
        ? root.hostShell.inspectorPropertySource(root.bindingTarget.item, root.bindingProperty) : ({})
    readonly property string fallbackReading: {
        if (root.bindingFallbackEditState === 1) return "本次清空（待应用）"
        if (root.bindingFallbackEditState === 2) {
            const parsed = root.parseFallbackValue(root.bindingFallback)
            return parsed.ok && root.hostShell
                ? "本次：" + root.hostShell.fallbackReading(parsed.value) + "（待应用）"
                : "本次新值（待应用）"
        }
        return "未修改 · 当前：" + (root.committedSource.fallback || "未配置")
    }

    property bool editorReady: false
    property bool bindingDraftTouched: false
    property string activeFormDraftKey: ""
    property int activeFormDiscardEpoch: -1
    property bool switchingForm: false
    property string bindingProperty: ""
    property string pendingPropertyChange: ""
    property string bindingTag: ""
    property string bindingSourcePath: ""
    property string bindingFallback: ""
    // #3073 R2 BLOCKER 1：Fallback 编辑三态（由真实 UI 编辑动作驱动，而非靠空字符串猜测）。
    // 0=未修改（提交保留既有值/类型）、1=主动清空（点「清空默认值」或删空输入框）、
    // 2=输入新值（按正式 valueType 解析为 number/bool/string）。
    property int bindingFallbackEditState: 0
    property int bindingSourcePathEditState: 0
    // 当前绑定在正式模型中的数据类型约束（options.valueType），决定文本解析方式。
    property string bindingFallbackValueType: ""
    // 载入该绑定时的原始 typed fallback，用于无显式 valueType 时推断类型。
    property var bindingFallbackOriginal: undefined
    property string bindingFallbackError: ""
    // 类型下拉：auto / number / bool / string。auto 依据正式 valueType 或原始值类型推断。
    property string bindingFallbackTypeMode: "auto"
    // 回填编辑器时为 true，避免程序化写入伪装成「用户编辑」。
    property bool _loadingEditor: false
    property var actionTriggerOptions: ["故障", "启动", "停止", "急停"]
    property string actionTrigger: ""
    property string actionType: "setProperty"
    property string actionTarget: ""
    property string actionProperty: ""
    property string actionValue: ""
    // #1177：可绑定点位来自工程事实（canonical content.data.tags 的投影），由宿主壳注入。
    // 不再从进程内 tagManager 或 demo 兜底数组取——那会与工程内实际点位不一致。
    property var projectTags: []
    // 当前对象上下文：只展示用户可读名称/类型与绑定分布，不把 objectId/sourceRef 当主操作语言。
    property string tagSearch: ""
    property string bindingStatusMessage: ""
    property var industrialMemberChoices: []
    property int selectedMemberChoiceIndex: -1
    property string selectedMemberConnectionId: ""
    property var currentMemberRefs: []
    function refreshSelectedMemberRefs() {
        const ctrl = typeof projectDocumentController !== "undefined" ? projectDocumentController : null
        const oid = root.hostShell ? root.bindingWidgetId : ""
        root.currentMemberRefs = ctrl && ctrl.hasEditingSession && oid
            ? (ctrl.editingMemberPresentationRefs() || []).filter(function(r) { return r.widgetId === oid })
            : []
    }
    function resetMemberSelection() {
        root.selectedMemberConnectionId = ""
        root.selectedMemberChoiceIndex = -1
        root.memberLinkFeedback = ""
        root.refreshSelectedMemberRefs()
    }
    property string memberLinkFeedback: ""
    function reloadMemberChoices() {
        const ctrl = (typeof projectDocumentController !== "undefined")
            ? projectDocumentController : null
        if (!ctrl || !ctrl.hasEditingSession) {
            root.industrialMemberChoices = []
            root.resetMemberSelection()
            return
        }
        const connections = ctrl.editingMeasurementConnections() || []
        const objects = ctrl.editingObjectInstances() || []
        const types = ctrl.editingObjectTypes() || []
        const apps = ctrl.editingApplicationInstances() || []
        const choices = []
        for (let i = 0; i < connections.length; ++i) {
            const c = connections[i]
            const t = c && c.target
            if (!t || !c.id) continue
            const obj = objects.find(function(o) { return o.id === t.objectInstanceId })
            if (!obj) continue
            const type = types.find(function(d) {
                return d.id === obj.typeRef.id && d.version === obj.typeRef.version
            })
            const m = type && (type.members || []).find(function(x) { return x.id === t.memberId })
            if (!m) continue
            const app = apps.find(function(a) { return a.id === c.applicationInstanceId })
            if (!app || c.direction !== "Read" || c.resolution !== "Unresolved") continue
            choices.push({ id:c.id, objectId:obj.id, applicationId:app.id,
                name:app.name + " / " + obj.name + " / " + m.name })
        }
        root.industrialMemberChoices = choices
        root.selectedMemberChoiceIndex = choices.findIndex(function(c) { return c.id === root.selectedMemberConnectionId })
        if (root.selectedMemberChoiceIndex < 0) root.selectedMemberConnectionId = ""
        root.refreshSelectedMemberRefs()
    }
    function linkSelectedIndustrialMember() {
        const chosen = root.industrialMemberChoices.find(function(c) { return c.id === root.selectedMemberConnectionId })
        if (!chosen || !hostShell || !root.bindingPropertyValid
                || !hostShell.validateBindingEditorTarget(root.bindingTargetKey)) {
            root.memberLinkFeedback = "请先选择当前组件的显示属性和具体工业对象测量成员"
            return
        }
        const ok = hostShell.linkSelectedWidgetToMemberConnection(chosen.id, root.bindingProperty)
        root.memberLinkFeedback = ok
            ? "已建立工程成员引用（设计态）；不代表已有实时值"
            : (hostShell.statusMessage || "成员引用创建失败")
        if (ok) root.refreshSelectedMemberRefs()
    }
    Connections {
        target: (typeof projectDocumentController !== "undefined")
            ? projectDocumentController : null
        function onEditingDocumentChanged() { root.reloadMemberChoices() }
    }
    property string newTagName: ""
    property string newTagDataType: "double"
    property string newTagUnit: ""

    // 点位注入有两种形态：宿主用 projectTagNames() 的字符串数组，或 {name} 对象数组。
    // 统一取点位名称，否则默认值/过滤/选中在字符串数组下恒取到空串。
    function tagNameOf(entry) {
        if (entry === null || entry === undefined) return ""
        if (typeof entry === "object") return String(entry.name || "")
        return String(entry)
    }
    readonly property var filteredTags: (function () {
        const all = root.hasSelectedObject ? (root.projectTags || []) : []
        const needle = root.tagSearch.trim().toLowerCase()
        const out = []
        for (let i = 0; i < all.length; ++i) {
            const t = all[i]
            const name = root.tagNameOf(t)
            if (!needle || name.toLowerCase().indexOf(needle) >= 0) out.push(t)
        }
        return out
    })()

    readonly property string objectDisplayName: {
        return root.bindingTarget ? root.bindingTarget.label : "未选中对象"
    }

    readonly property string objectTypeName: {
        const w = root.bindingTarget ? root.bindingTarget.item : null
        if (!w) return ""
        if (root.hostShell) return root.hostShell.bindingTargetTypeReadingName()
        if (w.componentType && String(w.componentType).length > 0) return String(w.componentType)
        return w.type ? String(w.type) : ""
    }

    function currentSourceRefs() {
        const out = []
        const add = function (ref) {
            if (!ref) return
            const s = String(ref)
            if (out.indexOf(s) < 0) out.push(s)
        }
        const list = root.bindingEntries()
        for (let i = 0; i < list.length; ++i) add(list[i].tag)
        return out
    }

    // 复制图元后最危险的场景：第二台泵仍读取第一台泵的点位。用用户语言明示共用点位。
    function sharedSourceRefs() {
        if (!hostShell || !root.bindingWidgetId) return []
        const mine = root.currentSourceRefs()
        if (mine.length === 0) return []
        const shared = []
        const scan = function (refs) {
            for (let k = 0; k < refs.length; ++k) {
                if (mine.indexOf(String(refs[k])) >= 0 && shared.indexOf(String(refs[k])) < 0)
                    shared.push(String(refs[k]))
            }
        }
        const instances = typeof hostShell.projectModelInstances === "function"
            ? hostShell.projectModelInstances() : []
        const counts = Object.create(null)
        for (const item of instances) {
            if (item && item.id) counts[item.id] = (counts[item.id] || 0) + 1
        }
        for (const item of instances) {
            if (!item || !item.id || counts[item.id] !== 1 || item.id === root.bindingWidgetId) continue
            const rows = hostShell.bindingRowsForInstance(item)
            scan(rows.map(function(b) { return b.tag }))
        }
        return shared
    }

    function boundPropertyCount() { return root.bindingEntries().length }

    function tagIndexInFiltered(name) {
        for (let i = 0; i < root.filteredTags.length; ++i) {
            if (root.tagNameOf(root.filteredTags[i]) === String(name)) return i
        }
        return -1
    }

    function createTagHere() {
        if (!hostShell || typeof hostShell.addProjectTag !== "function") return
        const ok = hostShell.addProjectTag({
            name: root.newTagName, dataType: root.newTagDataType, unit: root.newTagUnit, description: ""
        })
        if (!ok) {
            root.bindingStatusMessage = hostShell.statusMessage || "点位创建失败"
            newTagDialog.open()
            return
        }
        root.bindingDraftTouched = true
        root.bindingTag = String(root.newTagName).trim()
        root.tagSearch = ""
        root.bindingStatusMessage = "已新增点位 " + root.bindingTag + "，可直接选择并更新绑定（保存工程后生效）。"
        root.newTagName = ""
        root.newTagUnit = ""
    }

    function validateHere() {
        if (!hostShell || typeof hostShell.runValidation !== "function") return
        hostShell.runValidation()
        const errs = hostShell.validationErrors || []
        const warns = hostShell.validationWarnings || []
        root.bindingStatusMessage = "就地校验：" + errs.length + " 个阻断，" + warns.length + " 个警告"
            + (hostShell.validationStale ? "（结果已过期，请重新校验）" : "")
    }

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

    Flickable {
        id: bindingFlick
        objectName: "bindingEditorScroll"
        anchors.fill: parent
        anchors.margins: tokens.spaceMd
        clip: true
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: bindingContent.implicitHeight
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        function revealFocusedControl() {
            const win = root.Window.window
            const focused = win ? win.activeFocusItem : null
            if (!focused || !root.visible) return
            let ancestor = focused
            while (ancestor && ancestor !== bindingContent) ancestor = ancestor.parent
            if (!ancestor) return
            const p = focused.mapToItem(bindingContent, 0, 0)
            const margin = tokens.spaceSm
            let target = contentY
            if (p.y < contentY + margin) target = p.y - margin
            else if (p.y + focused.height > contentY + height - margin)
                target = p.y + focused.height + margin - height
            contentY = Math.max(0, Math.min(Math.max(0, contentHeight - height), target))
        }
        Connections {
            target: root.Window.window
            function onActiveFocusItemChanged() { Qt.callLater(bindingFlick.revealFocusedControl) }
        }

    ColumnLayout {
        id: bindingContent
        // A desktop form has a readable measure; the same content contracts
        // to the Inspector and reserves a scrollbar/focus-ring gutter.
        width: Math.max(0, Math.min(bindingFlick.width - tokens.spaceMd, 760))
        spacing: tokens.spaceSm

        Label {
            text: root.actionEditingAvailable ? "绑定与动作" : "点位与成员绑定"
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
            implicitHeight: Math.max(56, targetHeader.implicitHeight + 2 * tokens.spaceSm)

            ColumnLayout {
                id: targetHeader
                anchors.fill: parent
                anchors.margins: tokens.spaceSm
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: root.objectDisplayName + (root.objectTypeName ? (" · " + root.objectTypeName) : "")
                    color: root.inkColor
                    font.pixelSize: tokens.fontSm
                    font.bold: true
                    font.family: root.bodyFontFamily
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: root.hasSelectedObject
                        ? "已绑定 " + root.boundPropertyCount() + " 项；其余属性使用图元静态值。点选属性即可改绑或解绑。"
                        : "请先在画面中选中图元，再打开绑定编辑器。当前没有可编辑目标。"
                    objectName: "bindingTargetSummary"
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.sharedSourceRefs().length > 0
                    text: "注意：与另一对象共用点位 " + root.sharedSourceRefs().join("、")
                        + "。若这是第二台设备，请逐项改绑到本设备的点位。"
                    color: HyTokens.stateWarning
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    wrapMode: Text.WordWrap
                }
            }
        }

        Button {
            Layout.alignment: Qt.AlignLeft
            visible: !!root.hostShell && !root.hasSelectedObject && !root.hostShell.canvasActive
            text: "返回画面选择图元"
            onClicked: root.hostShell.navigateTo("screen.canvas")
        }
        Button {
            objectName: "returnToSelectedBindingCanvas"
            Layout.alignment: Qt.AlignLeft
            visible: !!root.hostShell && !root.hostShell.canvasActive && root.hasSelectedObject
            text: "返回原图元"
            onClicked: root.hostShell.returnToBindingCanvas()
        }
        RowLayout {
            Layout.fillWidth: true
            visible: !!root.hostShell && root.hostShell.canvasActive && root.hasSelectedObject
            Button {
                objectName: "openSelectedBindingEditor"
                Layout.fillWidth: true
                text: "编辑绑定"
                onClicked: root.hostShell.openCanvasBindingEditor(root.bindingWidgetId)
            }
            Button {
                objectName: "openSelectedPointBinding"
                Layout.fillWidth: true
                visible: root.bindingPropertyOptions.indexOf("value") >= 0
                text: "点位快捷绑定"
                onClicked: root.hostShell.openCanvasPointBinding(root.bindingWidgetId)
            }
        }
        Rectangle {
            Layout.fillWidth: true
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            objectName: "bindingConfigurationCard"
            implicitHeight: bindingConfiguration.implicitHeight + 2 * tokens.spaceMd
            visible: root.hasSelectedObject

            ColumnLayout {
                id: bindingConfiguration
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
                            color: tokens.pageTextMuted
                        }

                        Text {
                            // 设计态编辑器：不显示 Live，避免暗示已连接实时数据源。
                            text: "设计态"
                            color: tokens.pageTextMuted
                            font.pixelSize: tokens.fontXs
                            font.family: root.bodyFontFamily
                        }
                    }

                    Button {
                        objectName: "discardBindingForm"
                        text: "放弃表单"
                        Accessible.description: "仅放弃未应用编辑，不解除工程绑定"
                        enabled: root.hasSelectedObject && root.bindingProperty.length > 0
                        onClicked: root.resetBindingEditor()
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.topMargin: tokens.spaceXs
                    text: "绑定目标"
                    color: root.inkColor
                    font.pixelSize: tokens.fontXs
                    font.bold: true
                    font.family: root.headingFontFamily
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
                        objectName: "bindingPropertyCombo"
                        Accessible.name: "绑定目标属性"
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject && root.bindingPropertyOptions.length > 0
                        model: root.bindingPropertyOptions
                        currentIndex: root.hasSelectedObject ? root.bindingPropertyOptions.indexOf(root.bindingProperty) : -1
                        displayText: currentIndex < 0
                            ? (root.bindingProperty.length > 0 ? "旧草稿属性不可用，请重新选择" : "请选择属性")
                            : root.propertyReadingName(currentText)
                        delegate: ItemDelegate {
                            required property int index
                            required property var modelData
                            width: bindingPropertyCombo.width
                            text: root.propertyReadingName(String(modelData))
                            highlighted: bindingPropertyCombo.highlightedIndex === index
                        }
                        onActivated: {
                            root.requestBindingProperty(currentText)
                            // Restore the authoritative projection after any user activation,
                            // including a deferred choice. A plain assignment would break
                            // the binding and future keyboard steps would use a stale index.
                            currentIndex = Qt.binding(function() {
                                return root.hasSelectedObject
                                    ? root.bindingPropertyOptions.indexOf(root.bindingProperty) : -1
                            })
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    ColumnLayout {
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        visible: root.pendingPropertyChange.length > 0
                        spacing: HyTokens.spaceXs
                        Label {
                            Layout.fillWidth: true
                            text: "当前属性有未应用编辑，尚未切换至 " + root.propertyReadingName(root.pendingPropertyChange)
                            color: HyTokens.stateWarning
                            font.pixelSize: HyTokens.fontSizeCaption
                            wrapMode: Text.Wrap
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: tokens.spaceSm
                            HyButton {
                                objectName: "applyAndSwitchBindingProperty"
                                variant: "primary"
                                text: "应用并切换"
                                enabled: root.bindingCommitReady
                                onClicked: root.resolvePendingPropertyChange(true)
                            }
                            HyButton {
                                objectName: "discardAndSwitchBindingProperty"
                                variant: "secondary"
                                text: "放弃并切换"
                                Accessible.description: "放弃本次编辑，不解除原绑定"
                                onClicked: root.resolvePendingPropertyChange(false)
                            }
                            HyButton {
                                objectName: "cancelBindingPropertyChange"
                                variant: "ghost"
                                text: "取消"
                                onClicked: root.pendingPropertyChange = ""
                            }
                        }
                    }
                    Label {
                        text: "点位搜索"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject
                        placeholderText: "按点位名称过滤"
                        text: root.tagSearch
                        onTextChanged: root.tagSearch = text
                        color: root.inkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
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
                        objectName: "bindingTagCombo"
                        Accessible.name: "绑定来源点位"
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject && root.filteredTags.length > 0
                        model: root.filteredTags
                        currentIndex: root.hasSelectedObject ? root.tagIndexInFiltered(root.bindingTag) : -1
                        displayText: currentIndex < 0
                            ? (root.bindingTag.length > 0
                                ? (root.bindingTagValid ? "当前：" + root.bindingTag + "（已过滤）" : "旧草稿点位不可用，请重新选择")
                                : "请选择点位")
                            : currentText
                        onActivated: {
                            const picked = root.filteredTags[currentIndex]
                            const tag = root.tagNameOf(picked) || currentText
                            if (tag !== root.bindingTag) root.bindingDraftTouched = true
                            root.bindingTag = tag
                            root.bindingTagChangedByUser(root.bindingTag)
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    // 分组标题（跨两列）：把设置项按语义分段，避免表单无差别纵向堆叠。
                    Label {
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        Layout.topMargin: tokens.spaceSm
                        text: "数据源与回退"
                        color: root.inkColor
                        font.pixelSize: tokens.fontXs
                        font.bold: true
                        font.family: root.headingFontFamily
                    }

                    HyButton {
                        Layout.columnSpan: 2
                        Layout.alignment: Qt.AlignLeft
                        variant: "secondary"
                        text: "新建点位（留在当前对象）"
                        enabled: root.hasSelectedObject
                        onClicked: {
                            root.newTagName = ""
                            root.newTagUnit = ""
                            root.newTagDataType = "double"
                            newTagDialog.open()
                        }
                    }

                    // 无点位时明确指引，不用 demo 数据冒充可绑定项。
                    // 必须跨两列：否则这个提示会占一个网格单元，把后续所有
                    // 「标签 / 输入框」配对推歪（真机截图发现的错位）。
                    Label {
                        Layout.fillWidth: true
                        Layout.columnSpan: 2
                        visible: root.projectTags.length === 0
                        text: "尚未定义点位：请先在「数据 → Tag 与点位映射」中新建点位。"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                        wrapMode: Text.Wrap
                    }

                    Label {
                        text: "点位取值路径"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: bindingSourcePathField
                        objectName: "bindingSourcePathField"
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject
                        placeholderText: "value（默认）"
                        // 与 fallback 一致：不声明绑定，统一由显式回填驱动，避免绑定被解除后不对称。
                        text: ""
                        color: root.inkColor
                        font.family: root.monoFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: {
                            root.bindingSourcePath = text
                            root.bindingSourcePathChangedByUser(text)
                            if (!root._loadingEditor) root.userEditSourcePath(text)
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "回退值"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    TextField {
                        id: bindingFallbackField
                        objectName: "bindingFallbackField"
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject
                        placeholderText: "回退值（可选）"
                        // #3073 R2：不声明 text: root.bindingFallback 绑定。真实用户键入会解除
                        // 声明式绑定，之后程序化回填就会失效；改为一律由 loadBindingIntoEditor /
                        // resetBindingEditor / clearFallbackByUser 显式写 text，避免绑定被破坏。
                        text: ""
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: {
                            root.bindingFallback = text
                            root.bindingFallbackChangedByUser(text)
                            // #3073 R2：只有真实 UI 编辑（含 TextField.text 被用户/自动化改动）才改变三态；
                            // 程序化回填由 _loadingEditor 守卫，不能伪装成用户编辑。
                            if (!root._loadingEditor) root.userEditFallback(text)
                        }
                        background: Rectangle {
                            radius: tokens.radiusSm
                            color: root.panelAltColor
                            border.width: tokens.borderThin
                            border.color: root.borderColor
                        }
                    }

                    Label {
                        text: "回退值类型"
                        color: root.mutedInkColor
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                    }

                    // #3073 R2：类型约束显式可选。默认「自动」按 options.valueType / 原始值类型推断；
                    // 用户可强制「文本」以保留字符串 "5"，或强制「数值」「布尔」做严格合法性校验。
                    ComboBox {
                        id: bindingFallbackTypeCombo
                        objectName: "bindingFallbackTypeCombo"
                        Layout.fillWidth: true
                        enabled: root.hasSelectedObject
                        model: ["自动", "数值", "布尔", "文本"]
                        currentIndex: 0
                        onActivated: root.setFallbackTypeMode(currentIndex)
                    }
                }

                Label {
                    objectName: "bindingCommittedSource"
                    Layout.fillWidth: true
                    visible: root.hasSelectedObject && root.bindingProperty.length > 0
                    text: "当前工程配置：" + (root.committedSource.source || "—")
                        + " · 现场观测：" + (root.committedSource.observation || "—（未接入现场）")
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "bindingFallbackReading"
                    Layout.fillWidth: true
                    visible: root.hasSelectedObject && root.bindingProperty.length > 0
                    text: "回退：" + root.fallbackReading
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    wrapMode: Text.Wrap
                }
                Label {
                    Layout.fillWidth: true
                    Layout.topMargin: tokens.spaceSm
                    text: "校验与提交"
                    color: root.inkColor
                    font.pixelSize: tokens.fontXs
                    font.bold: true
                    font.family: root.headingFontFamily
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: tokens.spaceSm

                    HyButton {
                        objectName: "clearFallbackButton"
                        variant: "secondary"
                        text: "清空回退"
                        enabled: root.hasSelectedObject
                        // #3073 R2：显式「主动清空」动作，区别于「从未编辑」。
                        onClicked: root.clearFallbackByUser()
                    }

                    Label {
                        Layout.fillWidth: true
                        text: root.bindingFallbackError
                        // 用设计系统危险色 token，而非硬编码 hex（QSS001 样式散布门禁要求）。
                        // 这是文字色，必须用可读的危险色，不能用 soft 背景色。
                        color: HyTokens.stateCritical
                        font.pixelSize: tokens.fontXs
                        font.family: root.bodyFontFamily
                        visible: root.bindingFallbackError.length > 0
                        wrapMode: Text.WordWrap
                    }
                }

                HyButton {
                    objectName: "applyBindingButton"
                    Layout.alignment: Qt.AlignLeft
                    variant: "primary"
                    enabled: root.bindingCommitReady
                    text: root.bindingList.some(function(b) { return b.propertyName === root.bindingProperty })
                        ? "更新绑定" : "添加绑定"
                    onClicked: root.commitBinding()
                }

                Label {
                    Layout.fillWidth: true
                    text: root.bindingStatusMessage
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    visible: root.bindingStatusMessage.length > 0
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    text: "关联工业对象测量成员（设计期）"
                    color: root.inkColor
                    font.pixelSize: tokens.fontSm
                    font.family: root.bodyFontFamily
                    font.bold: true
                }
                ComboBox {
                    objectName: "bindingMemberChoice"
                    Accessible.name: "关联对象测量成员"
                    Layout.fillWidth: true
                    enabled: root.hasSelectedObject && root.industrialMemberChoices.length > 0
                    model: root.industrialMemberChoices.map(function(x) { return x.name })
                    currentIndex: root.selectedMemberChoiceIndex
                    displayText: root.selectedMemberConnectionId.length === 0 || currentIndex < 0
                        ? "请选择应用、对象及测量成员" : currentText
                    onActivated: function(index) {
                        const c = root.industrialMemberChoices[index]
                        root.selectedMemberConnectionId = c ? c.id : ""
                        root.selectedMemberChoiceIndex = index
                        currentIndex = Qt.binding(function() { return root.selectedMemberChoiceIndex })
                    }
                }
                HyButton {
                    objectName: "applyMemberBindingButton"
                    Layout.alignment: Qt.AlignLeft
                    variant: "secondary"
                    text: "将所选测量成员关联到当前属性"
                    enabled: root.bindingPropertyValid && root.selectedMemberConnectionId.length > 0
                    onClicked: root.linkSelectedIndustrialMember()
                }
                Repeater {
                    model: root.currentMemberRefs
                    delegate: RowLayout {
                        id: memberRefRow
                        required property var modelData
                        Layout.fillWidth: true
                        readonly property var memberChoice: root.industrialMemberChoices.find(function(c) {
                            return c.id === modelData.connectionId
                        }) || null
                        Label {
                            Layout.fillWidth: true
                            text: modelData.targetProperty + " ← " + (memberRefRow.memberChoice
                                ? memberRefRow.memberChoice.name : "引用不可用")
                            color: root.inkColor
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            text: "定位连接"
                            enabled: !!memberRefRow.memberChoice && !!root.hostShell
                            onClicked: {
                                const c = memberRefRow.memberChoice
                                if (c) root.hostShell.locateConnectionInData(c.id, c.objectId)
                            }
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: root.memberLinkFeedback
                    visible: root.memberLinkFeedback.length > 0
                    wrapMode: Text.WordWrap
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                }
                HyButton {
                    Layout.alignment: Qt.AlignLeft
                    variant: "secondary"
                    text: "在当前对象重新校验"
                    enabled: root.hasSelectedObject
                    onClicked: root.validateHere()
                }

                Label {
                    Layout.fillWidth: true
                    text: "现有绑定："
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    visible: root.bindingList.length > 0
                }

                ListView {
                    id: bindingList
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(root.bindingList.length * 36, 108)
                    model: root.bindingList
                    spacing: 4
                    clip: true
                    visible: root.bindingEntries().length > 0

                    delegate: Rectangle {
                        id: bindingRow
                        required property var modelData
                        width: bindingList.width
                        implicitHeight: 32
                        radius: tokens.radiusSm
                        color: root.bindingProperty === bindingRow.modelData.propertyName ? root.panelAltColor : "transparent"
                        border.width: 1
                        border.color: root.bindingProperty === bindingRow.modelData.propertyName ? root.accentColor : root.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: tokens.spaceXs
                            spacing: tokens.spaceXs

                            MouseArea {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                onClicked: root.requestBindingProperty(bindingRow.modelData.propertyName)
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    text: root.propertyReadingName(bindingRow.modelData.propertyName)
                                        + (bindingRow.modelData.legacyBindingModel ? " · 工程既有" : "")
                                    color: root.inkColor
                                    font.pixelSize: tokens.fontXs
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: bindingRow.modelData.tag + (bindingRow.modelData.sourcePath ? " → " + bindingRow.modelData.sourcePath : "")
                                    color: root.accentColor
                                    font.pixelSize: tokens.fontXs - 1
                                    font.family: root.monoFontFamily
                                }
                            }

                            ToolButton {
                                visible: !bindingRow.modelData.legacyBindingModel
                                text: "×"
                                onClicked: root.removeBinding(bindingRow.modelData.propertyName)
                            }
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: !!root.hostShell
            text: "当前工作区支持点位绑定；工程动作配置尚未接入，暂不可编辑。"
            color: root.mutedInkColor
            font.pixelSize: tokens.fontXs
            wrapMode: Text.WordWrap
        }

        Rectangle {
            Layout.fillWidth: true
            radius: tokens.radiusMd
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            objectName: "bindingsActionEditor"
            visible: root.actionEditingAvailable
            enabled: root.actionEditingAvailable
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
                        enabled: root.hasSelectedObject && root.actionTrigger.length > 0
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
                        enabled: root.hasSelectedObject && root.actionTriggerOptions.length > 0
                        model: root.actionTriggerOptions
                        currentIndex: Math.max(0, root.actionTriggerOptions.indexOf(root.actionTrigger))
                        onActivated: {
                            root.actionTrigger = currentText
                            root.actionTriggerChangedByUser(currentText)
                        }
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
                        enabled: root.hasSelectedObject
                        model: ["writeTag", "setProperty", "switchPage"]
                        currentIndex: actionTypeIndex(root.actionType)
                        onActivated: {
                            root.actionType = currentText
                            root.actionTypeChangedByUser(currentText)
                        }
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
                        enabled: root.hasSelectedObject
                        visible: root.actionType !== "switchPage" || root.actionType === ""
                        placeholderText: root.actionType === "writeTag" ? "标签名" : "组件ID"
                        text: root.actionTarget
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: {
                            root.actionTarget = text
                            root.actionTargetChangedByUser(text)
                        }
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
                        enabled: root.hasSelectedObject
                        visible: root.actionType === "setProperty"
                        placeholderText: "visible, text, value..."
                        text: root.actionProperty
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: {
                            root.actionProperty = text
                            root.actionPropertyChangedByUser(text)
                        }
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
                        enabled: root.hasSelectedObject
                        placeholderText: root.actionType === "switchPage" ? "page_1" : "0, true, hello..."
                        text: root.actionValue
                        color: root.inkColor
                        font.family: root.bodyFontFamily
                        font.pixelSize: tokens.fontXs
                        onTextChanged: {
                            root.actionValue = text
                            root.actionValueChangedByUser(text)
                        }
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
                    enabled: root.hasSelectedObject && root.actionTrigger.length > 0 && root.actionType.length > 0
                    text: root.actionTrigger.length > 0 ? "更新动作" : "添加动作"
                    onClicked: root.commitAction()
                }

                Label {
                    Layout.fillWidth: true
                    text: "现有动作："
                    color: root.mutedInkColor
                    font.pixelSize: tokens.fontXs
                    font.family: root.bodyFontFamily
                    visible: root.actionList.length > 0
                }

                ListView {
                    id: actionList
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(root.actionList.length * 36, 108)
                    model: root.actionList
                    spacing: 4
                    clip: true
                    visible: root.actionEntries().length > 0

                    delegate: Rectangle {
                        required property var modelData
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
                                onClicked: root.removeAction(modelData.trigger)
                            }
                        }
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
    }

    // 表单区按真实内容尺度设定，不再用过大固定高度制造空白灰块（可滚动容器仍承载完整内容）。
    property int actionSectionHeight: 300

    function actionTypeIndex(value) {
        const options = ["writeTag", "setProperty", "switchPage"]
        return Math.max(0, options.indexOf(value))
    }

    function bindingEntries() {
        return hostShell && typeof hostShell.bindingRowsForItem === "function"
            ? hostShell.bindingRowsForItem(root.bindingWidgetId) : []
    }

    // Read the same live effective binding as the list and save projection.
    // The last canvas may represent a different page or may not exist at all.
    function resolveFallbackContract(prop) {
        const entries = root.bindingEntries()
        const entry = entries.find(function(b) { return b.propertyName === prop })
        return entry ? { valueType: entry.valueType, original: entry.fallbackRaw }
            : { valueType: "", original: undefined }
    }

    // #3073 R2：把一条既有绑定回填进编辑器（用户点列表项），三态复位为「未修改」。
    // 控件不依赖声明式绑定，一律显式写 text；_loadingEditor 守卫避免回填被误判为用户编辑。
    function loadBindingIntoEditor(prop, tag, sourcePath, fallbackRaw, valueType) {
        const contract = root.resolveFallbackContract(prop)
        const fbText = (fallbackRaw === undefined || fallbackRaw === null) ? "" : String(fallbackRaw)
        const spText = sourcePath || ""
        root._loadingEditor = true
        root.bindingProperty = prop || ""
        root.bindingTag = tag || ""
        root.bindingSourcePath = spText
        root.bindingFallback = fbText
        bindingFallbackField.text = fbText
        bindingSourcePathField.text = spText
        root._loadingEditor = false
        // 回填完成后强制复位三态：即便 QML 属性信号延迟送达 onTextChanged，也不会残留 state=2。
        root.bindingFallbackValueType = valueType || contract.valueType
        root.bindingFallbackOriginal = (fallbackRaw !== undefined && fallbackRaw !== null)
            ? fallbackRaw : contract.original
        root.bindingFallbackTypeMode = "auto"
        if (bindingFallbackTypeCombo) bindingFallbackTypeCombo.currentIndex = 0
        root.bindingFallbackEditState = 0
        root.bindingSourcePathEditState = 0
        root.bindingFallbackError = ""
        root.bindingPropertyChangedByUser(root.bindingProperty)
        root.bindingTagChangedByUser(root.bindingTag)
    }

    // 顶部「清空」= 重置整个编辑器（不是把 fallback 清空），三态回到「未修改」。
    function resetBindingEditor() {
        root.pendingPropertyChange = ""
        root.switchingForm = true
        if (root.hostShell) root.hostShell.forgetBindingForm(root.activeFormDraftKey)
        root.bindingDraftTouched = false
        root.clearBindingForm()
        root.switchingForm = false
    }
    function clearBindingForm() {
        root._loadingEditor = true
        root.bindingProperty = ""
        root.bindingTag = ""
        root.bindingSourcePath = ""
        root.bindingFallback = ""
        bindingFallbackField.text = ""
        bindingSourcePathField.text = ""
        root._loadingEditor = false
        root.bindingFallbackValueType = ""
        root.bindingFallbackOriginal = undefined
        root.bindingFallbackTypeMode = "auto"
        if (bindingFallbackTypeCombo) bindingFallbackTypeCombo.currentIndex = 0
        root.bindingFallbackEditState = 0
        root.bindingSourcePathEditState = 0
        root.bindingFallbackError = ""
        root.clearBindingEditorRequested()
    }

    function setFallbackTypeMode(idx) {
        const modes = ["auto", "number", "bool", "string"]
        root.bindingFallbackTypeMode = modes[idx] || "auto"
        root.bindingFallbackError = ""
    }

    // 真实 TextField 编辑动作：空文本 = 主动清空，非空 = 输入新值。
    function userEditFallback(text) {
        root.bindingFallbackError = ""
        root.bindingFallbackEditState = (String(text).length === 0) ? 1 : 2
    }
    function userEditSourcePath(text) {
        root.bindingSourcePathEditState = (String(text).length === 0) ? 1 : 2
    }
    // 显式「清空默认值」按钮：与「从未编辑」严格区分。
    function clearFallbackByUser() {
        root._loadingEditor = true
        root.bindingFallback = ""
        bindingFallbackField.text = ""
        root._loadingEditor = false
        root.bindingFallbackEditState = 1
        root.bindingFallbackError = ""
    }

    // #3073 R3：正式模型的 options.valueType 是类型事实源。把值类型归一为 number/bool/string，
    // 未知 valueType 返回空串表示「无硬约束」（此时仅按原始值做弱推断）。
    function formalFallbackMode(vt) {
        const t = String(vt || "").toLowerCase()
        if (t === "bool" || t === "boolean") return "bool"
        if (t === "double" || t === "float" || t === "number" || t === "real" ||
            t === "int" || t === "integer" || t === "long" || t === "short") return "number"
        if (t === "string" || t === "text") return "string"
        return ""
    }

    // #3073 R2/R3：按正式类型约束把 UI 文本解析成 JSON 原生类型。
    //  - 空串 => ""（主动清空，string），零值 "0" 是合法数值，绝不当空处理。
    //  - 正式 valueType 存在时，显式下拉选择与之不兼容的类型一律拒绝，避免落盘
    //    「valueType=double, fallback="5"」这类矛盾组合（R3 Owner 反例 A）。
    //  - number/bool 模式做严格合法性校验，非法输入拒绝提交并给出错误，不静默改类型。
    //  - 无正式类型约束时 string 模式 / auto 弱推断保留合法字符串（"5"/"true"/"good" 不被误转）。
    function parseFallbackValue(text) {
        const s = String(text)
        if (s.length === 0) return { ok: true, value: "", cleared: true }
        const vt = String(root.bindingFallbackValueType || "").toLowerCase()
        const formal = root.formalFallbackMode(vt)
        const orig = root.bindingFallbackOriginal
        let mode = root.bindingFallbackTypeMode
        const explicitMode = (mode !== "auto")
        if (formal.length > 0 && explicitMode && mode !== formal) {
            return { ok: false, error: "回退类型与正式模型 valueType=" + vt
                + " 不兼容（所选 " + mode + "）；请改用「自动」或 " + formal + " 类型" }
        }
        // auto 下只有「正式模型的 valueType」才构成硬类型约束；原始值类型仅作弱推断。
        if (mode === "auto") {
            if (formal.length > 0) mode = formal
            else if (typeof orig === "number") mode = "infer-number"
            else if (typeof orig === "boolean") mode = "infer-bool"
            else mode = "string"
        }
        // 解析结果必须仍与正式类型一致（防御：任何绕过 UI 的路径都不允许写入矛盾值）。
        const guard = function (v) {
            if (formal.length > 0) {
                const actual = (typeof v === "number") ? "number"
                    : (typeof v === "boolean") ? "bool" : "string"
                if (actual !== formal)
                    return { ok: false, error: "回退值类型 " + actual + " 与正式 valueType=" + vt + " 不一致" }
            }
            return { ok: true, value: v, cleared: false }
        }
        const numericRe = /^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/
        const strict = (mode === "number" || mode === "bool") && (explicitMode || formal.length > 0)
        if (mode === "number" || mode === "infer-number") {
            const t = s.trim()
            if (numericRe.test(t) && isFinite(Number(t))) return guard(Number(t))
            if (strict) return { ok: false, error: "回退值必须是数值（收到 \"" + s + "\"）" }
            return guard(s)   // 弱推断：保留合法字符串
        }
        if (mode === "bool" || mode === "infer-bool") {
            const t = s.trim().toLowerCase()
            if (t === "true") return guard(true)
            if (t === "false") return guard(false)
            if (strict) return { ok: false, error: "回退值必须是 true 或 false（收到 \"" + s + "\"）" }
            return guard(s)   // 弱推断：保留合法字符串
        }
        return guard(s)
    }

    function actionEntries() {
        if (!root.actionEditingAvailable) return []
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

    // 原型自给：壳内无宿主时，提交/删除直接写入本地 selectedItem.nodeData 并刷新
    // 本地列表；同时仍发射宿主通知信号（宿主存在时由宿主接管持久化）。
    property var bindingList: []
    property var actionList: []

    function refreshLists() {
        root.bindingList = root.bindingEntries()
        root.actionList = root.actionEntries()
    }

    // Never initialize an existing property's form from the first Tag in the
    // project. This is its actual committed source, not a suggested rewrite.
    function hydrateBindingProperty(prop) {
        const entry = root.bindingEntries().find(function(b) { return b.propertyName === prop })
        const before = root.switchingForm
        root.switchingForm = true
        if (entry)
            root.loadBindingIntoEditor(prop, entry.tag, entry.sourcePath || "",
                entry.fallbackRaw, entry.valueType || "")
        else {
            root.loadBindingIntoEditor(prop, "", "", undefined, "")
            root.ensureInitialTag()
        }
        root.bindingDraftTouched = false
        root.switchingForm = before
    }
    function requestBindingProperty(prop) {
        if (!prop || !root.hasSelectedObject || root.bindingPropertyOptions.indexOf(prop) < 0) return false
        if (prop === root.bindingProperty) { root.pendingPropertyChange = ""; return true }
        if (root.bindingDraftTouched || root.bindingFallbackEditState !== 0 || root.bindingSourcePathEditState !== 0) {
            root.pendingPropertyChange = prop
            return false
        }
        root.pendingPropertyChange = ""
        root.bindingStatusMessage = ""
        root.hydrateBindingProperty(prop)
        return true
    }
    function resolvePendingPropertyChange(apply) {
        const prop = root.pendingPropertyChange
        if (!prop || !root.hasSelectedObject || root.bindingPropertyOptions.indexOf(prop) < 0) return false
        if (apply) {
            if (!root.commitBinding()) return false
        } else {
            root.switchingForm = true
            if (root.hostShell) root.hostShell.forgetBindingForm(root.activeFormDraftKey)
            root.bindingDraftTouched = false
            root.bindingFallbackEditState = 0
            root.bindingSourcePathEditState = 0
            root.switchingForm = false
        }
        root.pendingPropertyChange = ""
        return root.requestBindingProperty(prop)
    }
    function ensureInitialProperty() {
        if (!root.hasSelectedObject) return
        if (!root.bindingProperty && root.bindingPropertyOptions.length > 0)
            root.bindingProperty = String(root.bindingPropertyOptions[0])
    }
    // 点位下拉 currentIndex 在 bindingTag 为空时经 Math.max(0,…) 显示首项；
    // 显示与内部状态保持一致，否则「添加绑定」在看似可选的状态下被禁用（试用实测）。
    function ensureInitialTag() {
        if (root.bindingTag.length > 0) return
        if (!root.hasSelectedObject) return
        if (root.bindingEntries().some(function(b) { return b.propertyName === root.bindingProperty })) return
        const tags = root.filteredTags
        if (tags.length > 0) root.bindingTag = root.tagNameOf(tags[0])
    }
    function rememberTargetForm() {
        if (!root.editorReady || root.switchingForm || root._loadingEditor
                || !root.hostShell || !root.activeFormDraftKey
                || root.activeFormDiscardEpoch !== root.hostShell.bindingFormDiscardEpoch) return
        if (!root.bindingDraftTouched && root.bindingFallbackEditState === 0
                && root.bindingSourcePathEditState === 0) return
        root.hostShell.rememberBindingForm(root.activeFormDraftKey, {
            property: root.bindingProperty, tag: root.bindingTag,
            sourcePath: root.bindingSourcePath, fallback: root.bindingFallback,
            sourcePathState: root.bindingSourcePathEditState,
            fallbackState: root.bindingFallbackEditState,
            fallbackMode: root.bindingFallbackTypeMode
        })
    }
    function resetTargetEditor() {
        if (!root.editorReady) return
        root.rememberTargetForm()
        root.switchingForm = true
        root.pendingPropertyChange = ""
        root.activeFormDraftKey = root.bindingTarget ? root.bindingTarget.draftKey : ""
        root.activeFormDiscardEpoch = root.hostShell ? root.hostShell.bindingFormDiscardEpoch : -1
        root.clearBindingForm()
        root.tagSearch = ""
        root.resetMemberSelection()
        root.bindingDraftTouched = false
        root.bindingStatusMessage = ""
        const draft = root.hostShell && root.activeFormDraftKey
            ? root.hostShell.bindingFormDrafts[root.activeFormDraftKey] : null
        if (draft) {
            // Read the current formal fallback contract again; restore only
            // the user's unapplied form, not an old copy of engineering facts.
            root.loadBindingIntoEditor(draft.property, draft.tag, draft.sourcePath, undefined, "")
            root._loadingEditor = true
            root.bindingSourcePath = draft.sourcePath
            root.bindingFallback = draft.fallback
            bindingSourcePathField.text = draft.sourcePath
            bindingFallbackField.text = draft.fallback
            root._loadingEditor = false
            root.bindingSourcePathEditState = draft.sourcePathState
            root.bindingFallbackEditState = draft.fallbackState
            root.bindingFallbackTypeMode = draft.fallbackMode
            bindingFallbackTypeCombo.currentIndex = ["auto", "number", "bool", "string"].indexOf(draft.fallbackMode)
            root.bindingDraftTouched = true
            root.bindingStatusMessage = root.bindingCommitReady
                ? "已恢复此对象未应用的绑定表单；已按当前工程契约核对，确认后才写入工程。"
                : "旧草稿属性或点位已不存在，请重新选择后再应用；未写入工程。"
        } else {
            root.ensureInitialProperty()
            if (root.bindingProperty) root.hydrateBindingProperty(root.bindingProperty)
        }
        root.refreshLists()
        root.switchingForm = false
    }
    onBindingDraftTouchedChanged: root.rememberTargetForm()
    onBindingPropertyChanged: root.rememberTargetForm()
    onBindingTagChanged: root.rememberTargetForm()
    onBindingSourcePathChanged: root.rememberTargetForm()
    onBindingFallbackChanged: root.rememberTargetForm()
    onBindingSourcePathEditStateChanged: root.rememberTargetForm()
    onBindingFallbackEditStateChanged: root.rememberTargetForm()
    onBindingFallbackTypeModeChanged: root.rememberTargetForm()
    Component.onDestruction: root.rememberTargetForm()
    onBindingTargetKeyChanged: root.resetTargetEditor()
    onBindingPropertyOptionsChanged: if (root.editorReady) root.ensureInitialProperty()
    onFilteredTagsChanged: if (root.editorReady) root.ensureInitialTag()

    Component.onCompleted: {
        root.editorReady = true
        root.reloadMemberChoices()
        root.resetTargetEditor()
    }
    Connections {
        target: root.hostShell
        function onCurrentProjectChanged() { root.resetMemberSelection(); root.reloadMemberChoices() }
        function onObjectBindingsChanged() { root.refreshLists() }
    }

    // #3073 R2：bindings 真实提交路径。「更新绑定」按钮 onClicked 直接调用本函数。
    // 三态由控件编辑动作驱动：0=未修改(undefined，保留既有值/类型)、1=主动清空("")、
    // 2=输入新值(按正式 valueType 解析成 number/bool/string)。非法输入不提交并报错。
    function commitBinding() {
        const prop = root.bindingProperty
        const tag = root.bindingTag
        if (!prop || !tag) return false
        if (hostShell && !root.bindingCommitReady) {
            root.bindingFallbackError = "当前属性或点位不可用，请重新选择"
            return false
        }
        if (hostShell && (!root.hasSelectedObject
                || !hostShell.validateBindingEditorTarget(root.bindingTargetKey))) {
            root.bindingFallbackError = "绑定目标已切换或不存在，请重新选择图元"
            return false
        }
        root.bindingFallbackError = ""
        const sp = (root.bindingSourcePathEditState === 0) ? undefined : root.bindingSourcePath
        let fb = undefined
        if (root.bindingFallbackEditState !== 0) {
            const raw = (root.bindingFallbackEditState === 1) ? "" : root.bindingFallback
            const parsed = root.parseFallbackValue(raw)
            if (!parsed.ok) {
                root.bindingFallbackError = parsed.error
                return false    // 非法输入：拒绝提交，保留既有值，不落盘
            }
            fb = parsed.value
        }
        if (hostShell) {
            if (!hostShell.bindTagToSelectedObject(tag, prop, sp, fb)) {
                root.bindingFallbackError = hostShell.statusMessage || "绑定失败：点位不属于当前工程"
                return false
            }
        } else if (root.selectedItem && root.selectedItem.nodeData) {
            if (!root.selectedItem.nodeData.bindings) root.selectedItem.nodeData.bindings = {}
            const local = { tag: tag, sourcePath: root.bindingSourcePath }
            if (fb !== undefined) local.fallbackValue = fb
            root.selectedItem.nodeData.bindings[prop] = local
        }
        // 提交成功后本次编辑动作结束，避免下一次仅改 tag 时把旧编辑重复当新值。
        root.switchingForm = true
        root.bindingFallbackEditState = 0
        root.bindingSourcePathEditState = 0
        root.bindingDraftTouched = false
        if (root.hostShell) root.hostShell.forgetBindingForm(root.activeFormDraftKey)
        root.switchingForm = false
        root.refreshLists()
        root.applyBindingRequested()
        return true
    }
    function removeBinding(propertyName) {
        if (hostShell) {
            if (!root.hasSelectedObject || !hostShell.validateBindingEditorTarget(root.bindingTargetKey)) return
            if (!hostShell.unbindTagFromSelectedObject(propertyName)) {
                root.bindingFallbackError = hostShell.statusMessage || "解除绑定失败"
                return
            }
        } else if (root.selectedItem && root.selectedItem.nodeData && root.selectedItem.nodeData.bindings) {
            delete root.selectedItem.nodeData.bindings[propertyName]
        }
        root.refreshLists()
        root.removeBindingRequested(propertyName)
    }
    function commitAction() {
        if (!root.actionEditingAvailable) return
        const target = root.selectedItem
        if (!target || !target.nodeData) return
        if (!target.nodeData.actions) target.nodeData.actions = {}
        const trigger = root.actionTrigger
        if (!trigger) return
        const spec = { type: root.actionType }
        if (root.actionType === "writeTag") { spec.tag = root.actionTarget; spec.value = root.actionValue }
        else if (root.actionType === "setProperty") { spec.property = root.actionProperty; spec.value = root.actionValue }
        else if (root.actionType === "switchPage") { spec.pageId = root.actionValue }
        target.nodeData.actions[trigger] = spec
        root.refreshLists()
        root.applyActionRequested()
    }
    function removeAction(triggerName) {
        if (!root.actionEditingAvailable) return
        const target = root.selectedItem
        if (!target || !target.nodeData || !target.nodeData.actions) return
        delete target.nodeData.actions[triggerName]
        root.refreshLists()
        root.removeActionRequested(triggerName)
    }

    Dialog {
        id: newTagDialog
        title: "新建工程点位"
        modal: true
        width: 380
        height: 280
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: root.createTagHere()

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: tokens.spaceMd
            spacing: tokens.spaceSm

            Label {
                text: "点位会加入当前工程定义；创建后直接返回当前绑定操作。"
                color: root.mutedInkColor
                font.pixelSize: tokens.fontXs
                font.family: root.bodyFontFamily
                wrapMode: Text.WordWrap
            }
            TextField {
                Layout.fillWidth: true
                placeholderText: "点位名称，如 pump2_pressure"
                text: root.newTagName
                onTextChanged: root.newTagName = text
            }
            ComboBox {
                Layout.fillWidth: true
                model: ["double", "int", "bool", "string"]
                currentIndex: 0
                onActivated: root.newTagDataType = currentText
            }
            TextField {
                Layout.fillWidth: true
                placeholderText: "单位（可选）"
                text: root.newTagUnit
                onTextChanged: root.newTagUnit = text
            }
        }
    }
}
