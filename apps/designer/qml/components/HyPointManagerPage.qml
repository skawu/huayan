pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components/point-import" as PImp

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // #1177 U2：接收 Shell 的共享选中身份与绑定表，使 canvas 选中对象 = 此处绑定目标。
    property string selectedObjectId: ""
    readonly property string pointBindingTargetKey: hostShell && hostShell.bindingEditorTarget
        ? hostShell.bindingEditorTarget.key : ""
    readonly property string pointBindingDraftKey: hostShell && hostShell.bindingEditorTarget
        ? hostShell.bindingEditorTarget.draftKey + "|point" : ""
    function restorePointBindingForm() {
        const draft = hostShell && root.pointBindingDraftKey
            ? hostShell.bindingFormDrafts[root.pointBindingDraftKey] : null
        if (tagInput) tagInput.text = draft ? draft.tag : ""
    }
    onPointBindingDraftKeyChanged: root.restorePointBindingForm()
    property var objectBindings: ({})
    property var currentBindings: []
    // Point-table selection is distinct from the shared canvas widget identity.
    property string selectedPointId: ""
    function focusPoint(pointId) {
        const id = String(pointId || "")
        if (!id) {
            root.selectedPointId = ""
            pointTable.focusPoint("")
            root.syncInspector()
            return true
        }
        if (!pointTable.focusPoint(id)) {
            pointHeader.searchText = ""; pointHeader.typeFilter = ""
            if (!pointTable.focusPoint(id)) return false
        }
        root.selectedPointId = id
        root.feedback = "已定位工程点位：" + pointTable.selectedPointName
        root.syncInspector()
        return true
    }
    function choosePoint(id) {
        const key=String(id||"")
        if (!key) {
            // A filter can temporarily hide a typed point; preserve its real
            // identity and Inspector instead of pretending an empty object tab.
            if (root.hostShell && root.hostShell.typedSelection.resourceKind==="point"
                    && root.selectedPointId
                    && (root.projectTags||[]).some(function(t){return t.id===root.selectedPointId})) {
                root.feedback="当前所选点位不在筛选结果；清除筛选可重新显示。"
                return
            }
            root.focusPoint("")
            return
        }
        const rows=(root.projectTags||[]).filter(function(t){return String(t.id||"")===key})
        if(rows.length!==1)return
        // Selecting within an explicit point document must match its typed
        // session. In the collection (or explicit canvas binding context),
        // selection remains subordinate and does not create extra editor tabs.
        if(root.hostShell && root.hostShell.typedSelection.resourceKind==="point"
                && root.hostShell.typedSelection.resourceId!==key
                && !root.hostShell.activateObjectTabWithFocus("point",key,"tags",String(rows[0].name||"未命名点位"),"",true))
            return
        root.focusPoint(key)
    }
    // #1177 U4：接收 Shell 的隔离模拟预览开关（边界在顶栏角标统一标注）。
    property bool simulationPreviewEnabled: false
    // #1177 阶段 D：宿主壳引用，供绑定写入走壳共享存储（与 bindings 一致）。
    property var hostShell: null
    // #1177 新建点位：工程 `content.data.tags` 的投影（由壳注入），本页只读 + 发意图。
    property var projectTags: []
    // 诊断面板默认折叠：让点表拿到足够高度显示真实数据 / 空态，不被底部遮挡。
    property bool showBindingHealth: false
    property string feedback: ""
    property var pointConnections: []
    function refreshPointConnections() {
        pointConnections = projectDocumentController ? projectDocumentController.editingMeasurementConnections() : []
    }
    function submitPoint(def) {
        if (!hostShell || !hostShell.projectReady) {
            feedback = "请先新建或打开工程"
            return false
        }
        if (!def || !String(def.name || "").trim()) {
            feedback = "点位名称不能为空"
            return false
        }
        const ok = hostShell.addProjectTag(def)
        feedback = ok ? "已新增点位定义，请保存工程"
            : (hostShell.statusMessage || "新增点位失败")
        return ok
    }
    function tagExists(name) {
        const tags = root.projectTags || []
        for (let i = 0; i < tags.length; ++i)
            if (tags[i] && String(tags[i].name) === String(name)) return true
        return false
    }

    // #1177 阶段 D：跨页绑定健康度（悬空诊断）。从 objectBindings + tagManager 实时计算，
    // 与 shell.runValidation 的悬空判定逻辑一致，但在数据/Tag 页常驻呈现，使用户能在绑定的
    // 「另一端」看到健康度，完成绑定闭环的可诊断性。
    property int healthyCount: 0
    property int danglingCount: 0
    property int designMemberRefCount: 0   // 设计期成员引用（非绑定、非运行值）
    property var danglingList: []
    property var tagUsageRows: []
    property string healthSummary: ""

    function computeHealth() {
        // 统一诊断：从工程权威投影取三类事实，不自建第二套规则。
        // 1) UI objectBindings（可编辑投影）；2) canonical bindingModels（正式绑定）；
        // 3) objectMemberConnections + memberPresentationRefs（设计期成员关联）。
        const obs = root.objectBindings || {}
        const dangling = []
        const usage = {}
        let healthy = 0
        const register = function (ref, prop, oid, kind) {
            if (!ref) return
            const key = String(ref)
            usage[key] = (usage[key] || 0) + 1
            if (root.tagExists(key)) healthy++
            else dangling.push({ objectId: oid || "", propertyName: prop || "",
                                 sourceRef: key, kind: kind || "binding" })
        }
        for (const oid in obs) {
            const binds = obs[oid] || []
            for (const b of binds) {
                const ref = (b && typeof b === "object") ? b.sourceRef : b
                const prop = (b && typeof b === "object") ? b.targetProperty : ""
                register(ref, prop, oid, "objectBinding")
            }
        }
        // 2) 正式 bindingModels 来自画布权威投影（含未打开画布时的 canonical）。
        const widgets = (root.hostShell && root.hostShell.lastCanvasWidgets) || []
        for (const w of widgets) {
            const wid = w.id || ""
            const bms = w.bindingModels || []
            for (const bm of bms) register(bm.sourceRef, bm.targetProperty, wid, "bindingModel")
        }
        // 3) 设计期成员连接与画面引用按稳定 connectionId 关联，不伪造运行值。
        const controller = (typeof projectDocumentController !== "undefined")
            ? projectDocumentController : null
        if (controller && typeof controller.editingMemberPresentationRefs === "function") {
            // 设计期成员引用不是绑定，也不是悬空；单独计数，不混入运行时健康度。
            root.designMemberRefCount = (controller.editingMemberPresentationRefs() || []).length
        }
        const total = healthy + dangling.length
        root.healthyCount = healthy
        root.danglingCount = dangling.length
        root.danglingList = dangling
        const live = []
        for (let i = 0; i < root.projectTags.length; ++i) {
            const t = root.projectTags[i]
            if (t && t.name) live.push(String(t.name))
        }
        const allTags = live.concat(Object.keys(usage).filter(function (t) { return live.indexOf(t) < 0 }))
        const rows = []
        for (const t of allTags) {
            const c = usage[t] || 0
            const ok = root.tagExists(t)
            rows.push({ tag: t, count: c, status: c === 0 ? "未绑定" : (ok ? "已绑定" : "悬空") })
        }
        root.tagUsageRows = rows
        root.healthSummary = (total === 0
            ? "暂无跨页绑定：在画面选中图元后，可以从绑定检查器打开点位快捷绑定。"
            : ("有效绑定 " + healthy + " 个，悬空绑定 " + dangling.length + " 个（指向已不存在的点位）。"))
            + (root.designMemberRefCount > 0
                ? " 另有 " + root.designMemberRefCount + " 条设计期成员引用（未接采集，非实时值）。" : "")
    }

    function refreshBindings() {
        const store = root.hostShell ? root.hostShell.objectBindings : root.objectBindings
        root.currentBindings = (store && store[root.selectedObjectId])
            ? store[root.selectedObjectId].slice() : []
    }
    onSelectedObjectIdChanged: { root.refreshBindings(); root.computeHealth() }
    onObjectBindingsChanged: { root.refreshBindings(); root.computeHealth() }
    onProjectTagsChanged: { root.computeHealth(); root.syncInspector() }
    // 工程事实变化（含成员连接/画面引用）即重算，避免统计滞后。
    Connections {
        target: (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        function onEditingDocumentChanged() { root.computeHealth(); root.refreshPointConnections() }
        function onEditingRevisionChanged() { root.computeHealth() }
    }
    // 第四层上下文：投影点位工程的真实统计与健康度，不展示未经证实的现场值。
    function syncInspector() {
        if (!hostShell || typeof hostShell.setContextSelection !== "function") return
        const matches = root.selectedPointId ? (root.projectTags || []).filter(function(t) { return String(t.id || "") === root.selectedPointId }) : []
        const point = matches.length === 1 ? matches[0] : null
        if (point) {
            hostShell.setContextSelection("工程点位 · " + (point.name || ""), [
                { label: "名称", value: String(point.name || "未命名") },
                { label: "单位", value: String(point.unit || "未配置") },
                { label: "数据类型", value: String(point.dataType || "未配置") },
                { label: "成员连接", value: root.pointConnections.filter(function(c){return String((c.source||{}).pointId||"")===root.selectedPointId}).length + " 条（设计期）" },
                { label: "边界", value: "设计期工程点位，非现场实时值。" }
            ])
            return
        }
        hostShell.setContextSelection("工程点位上下文", [
            { label: "点位定义", value: (root.projectTags || []).length + " 个（设计期）" },
            { label: "绑定健康度", value: root.healthSummary || "未计算" },
            { label: "悬空引用", value: (root.danglingList || []).length + " 处" },
            { label: "边界", value: "点位是工程定义；现场值与连接态由 Runtime/Adapter 验证，不在此页宣称。" }
        ])
    }
    onHealthSummaryChanged: root.syncInspector()
    Component.onCompleted: { root.refreshPointConnections(); root.computeHealth(); root.refreshBindings(); root.restorePointBindingForm(); root.syncInspector() }

    // #1177 新建点位：本页只收集输入并发出意图，落盘由壳的「保存」命令经 C++ 权威完成。
    // 明确标注这是「设计态点位定义」，不冒充已连接设备/实时值。
    Dialog {
        id: newPointDialog
        title: "新建点位（设计态定义）"
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        width: 380
        x: Math.max(0, (root.width - width) / 2)
        y: Math.max(0, (root.height - height) / 2)

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 8
            Label { text: "点位名称（唯一）"; font.pixelSize: 11 }
            TextField {
                id: tagNameField
                Layout.fillWidth: true
                placeholderText: "如 pump.pressure"
            }
            Label { text: "数据类型"; font.pixelSize: 11 }
            ComboBox {
                id: tagTypeCombo
                Layout.fillWidth: true
                model: ["double", "int", "bool", "string"]
            }
            Label { text: "单位"; font.pixelSize: 11 }
            TextField {
                id: tagUnitField
                Layout.fillWidth: true
                placeholderText: "如 MPa（可空）"
            }
            Label { text: "描述"; font.pixelSize: 11 }
            TextField {
                id: tagDescField
                Layout.fillWidth: true
                placeholderText: "可空"
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: "点位定义写入工程文件；设备连接与实时值由运行态负责，此处不产生实时数据。"
                color: HyTokens.textSecondary
                font.pixelSize: 10
            }
        }

        onOpened: {
            tagNameField.text = ""
            tagUnitField.text = ""
            tagDescField.text = ""
            tagTypeCombo.currentIndex = 0
            tagNameField.forceActiveFocus()
        }
        onAccepted: {
            const name = tagNameField.text.trim()
            root.submitPoint({
                name: name,
                dataType: tagTypeCombo.currentText,
                unit: tagUnitField.text.trim(),
                description: tagDescField.text.trim()
            })
        }
    }

    // #2991 场景复核修正：本页原在壳内再渲染一套 240px 深色侧导航，与应用壳的
    // 三层导航重复（双重导航、焦点分裂）。壳已提供 IA 三层导航，页面内容区
    // 直接铺满编辑器区域。
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Header bar with operation buttons + filter
        PImp.HyImportHeaderBar {
            id:pointHeader
            Layout.fillWidth: true
            availableTypes: Array.from(new Set((root.projectTags || []).map(function(t){return String(t.dataType||"未配置")}))).sort()
            canCreate:!!(root.hostShell&&root.hostShell.projectReady)
            canReturn:!!(root.hostShell&&root.hostShell.dataWorkbenchContextMatches(root.hostShell.dataPointReturnTarget)
                         && root.hostShell.typedSelection.resourceKind==="point"
                         && root.hostShell.typedSelection.resourceId===root.hostShell.dataPointReturnTarget.pointId)
            onReturnRequested:if(root.hostShell)root.hostShell.returnFromDataPoint()
            pointCount: (root.projectTags && typeof root.projectTags.length === "number")
                ? root.projectTags.length : 0
            onNewPointRequested: {
                if (root.hostShell && root.hostShell.projectReady)
                    newPointDialog.open()
                else
                    root.feedback = "请先新建或打开工程，再新增点位"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                Layout.fillWidth: true
                text: root.feedback
                visible: root.feedback.length > 0
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
            CheckBox {
                text: "绑定健康度"
                font.pixelSize: 11
                checked: root.showBindingHealth
                onToggled: root.showBindingHealth = checked
            }
        }

        // #1177 U2：选中对象 Tag 绑定卡——canvas 选中的画布对象身份即此处绑定目标，
        // 证明跨页共享同一 objectId（library 插入 → canvas 编辑 → tags 绑定）。
        Rectangle {
            Layout.fillWidth: true
            visible: root.selectedObjectId.length > 0
            radius: 10
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.textSecondary
            Layout.preferredHeight: root.selectedObjectId.length > 0
                ? 110 : Math.max(32, quickBindingBody.implicitHeight + 10)

            ColumnLayout {
                id: quickBindingBody
                anchors.fill: parent
                anchors.margins: root.selectedObjectId.length > 0 ? 12 : 5
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: selectedObjectId && root.hostShell && root.hostShell.bindingEditorTarget
                        ? ("明确绑定目标：" + root.hostShell.bindingEditorTarget.label + " · 数值属性")
                        : "未选中绑定目标。请从画面绑定检查器打开点位快捷绑定。"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.selectedObjectId.length > 0
                    spacing: 6

                    TextField {
                        id: tagInput
                        objectName: "pointManagerBindingInput"
                        Layout.fillWidth: true
                        implicitHeight: 30
                        placeholderText: "选择现有点位名称"
                        enabled: selectedObjectId.length > 0
                        onTextEdited: {
                            const key = root.pointBindingDraftKey
                            if (!key || !root.hostShell) return
                            if (text.length) root.hostShell.rememberBindingForm(key, { tag: text })
                            else root.hostShell.forgetBindingForm(key)
                        }
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                        // bgDeep 在 HyDesignerPageTheme 中未定义（原为 undefined 背景）；改用浅色令牌。
                        background: Rectangle { radius: 6; color: HyTokens.surfacePanel; border.width: 1; border.color: HyTokens.borderSubtleLight }
                    }

                    Button {
                        objectName: "pointManagerBindButton"
                        text: "绑定到选中对象"
                        enabled: selectedObjectId !== "" && tagInput.text.trim().length > 0
                            && !!(root.hostShell && root.hostShell.projectReady)
                        onClicked: {
                            const name = tagInput.text.trim()
                            if (!selectedObjectId || !name) return
                            if (!root.tagExists(name)) {
                                root.feedback = "当前工程不存在该点位：" + name + "。请先新增点位定义。"
                                return
                            }
                            if (root.hostShell) {
                                if (!root.hostShell.validateBindingEditorTarget(root.pointBindingTargetKey)
                                        || !root.hostShell.bindTagToSelectedObject(name, "value")) {
                                    root.feedback = root.hostShell.statusMessage || "绑定失败，请核对所选对象和目标属性。"
                                    return
                                }
                                root.feedback = "绑定已更新，请保存工程"
                                root.refreshBindings()
                                root.computeHealth()
                                root.hostShell.forgetBindingForm(root.pointBindingDraftKey)
                                tagInput.text = ""
                            }
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: root.selectedObjectId.length > 0
                    text: "已绑定：" + (currentBindings.length
                        ? currentBindings.map(function (b) { return (b && typeof b === "object") ? (b.sourceRef || "") : b }).join("，")
                        : "（无）")
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
            }
        }

        // #1177 阶段 D：跨页绑定健康度（悬空诊断）——在数据/Tag 页常驻呈现 runValidation 同款
        // 悬空判定，用户能在绑定的「另一端」看到健康度，完成绑定闭环的可诊断性。
        Rectangle {
            Layout.fillWidth: true
            visible: root.showBindingHealth
            radius: 10
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.textSecondary
            Layout.preferredHeight: healthInner.implicitHeight + 24

            ColumnLayout {
                id: healthInner
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Text {
                    text: "绑定健康度（跨页诊断）"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                    font.bold: true
                }

                Text {
                    Layout.fillWidth: true
                    text: root.healthSummary
                    color: root.danglingCount > 0 ? HyTokens.stateBad : HyTokens.stateGood
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                Repeater {
                    model: root.danglingList
                    delegate: Text {
                        id: danglingRow
                        required property var modelData
                        Layout.fillWidth: true
                        text: "⚠ 对象 " + danglingRow.modelData.objectId + " 的 " + (danglingRow.modelData.propertyName || "?") + " 绑定到已不存在的点位 " + danglingRow.modelData.sourceRef + "：请在绑定编辑器中重新绑定或删除。"
                        color: HyTokens.stateBad
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Text { Layout.fillWidth: true; text: "点位(Tag)"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10; font.bold: true }
                    Text { text: "绑定数"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10; font.bold: true }
                    Text { text: "状态"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10; font.bold: true }
                }
                Repeater {
                    model: root.tagUsageRows
                    delegate: RowLayout {
                        id: usageRow
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 6
                        Text { Layout.fillWidth: true; text: usageRow.modelData.tag; color: HyTokens.textPrimary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                        Text { text: String(usageRow.modelData.count); color: HyTokens.textPrimary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                        Text { text: usageRow.modelData.status; color: usageRow.modelData.status === "悬空" ? HyTokens.stateCritical : (usageRow.modelData.status === "已绑定" ? HyTokens.stateGood : HyTokens.textSecondary); font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeCaption }
                    }
                }
            }
        }

        // Point preview table (fills remaining space)
        PImp.HyPointPreviewTable {
            id: pointTable
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 140
            // #1177：点表展示工程真实点位定义，不再用硬编码 mock 冒充有数据。
            rows: root.projectTags
            connectionRows:root.pointConnections
            searchText:pointHeader.searchText
            typeFilter:pointHeader.typeFilter
            onPointSelected: function (id) { root.choosePoint(id) }
        }
    }
}
