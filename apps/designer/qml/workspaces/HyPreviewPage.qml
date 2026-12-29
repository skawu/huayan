pragma ComponentBehavior: Bound

// preview 预览与仿真（#1177 第一阶段：目的建设页面）
// 职责：以当前工程（未发布工作草稿）为隔离投影启动预览或仿真（IA 基线任务）；修订投影即当前工程，非历史基线。
// 交互：真实修订、画面与窗口选择 → 固定输入条件 → 启动/停止隔离回放
//       → 边界声明：该投影不是生产 RuntimeSnapshot。
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import Huayan.DesignSystem 1.0
import "../components" as DesignerComponents

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    property var workbench: ({})
    property var memberPresentationRefs: []
    property var currentProject: ({})
    property var projectProjection: ({})
    property string projectionBlockReason: ""
    property string projectFilePath: ""
    property int editingRevision: -1
    property string validationFactKey: ""
    property bool simulationPreviewEnabled: true
    readonly property var previewModel: (root.workbench && root.workbench.preview)
        ? root.workbench.preview
        : ({ eligible: false, reason: "工作台模型未就绪", revisionState: "rejected",
             revisionNote: "工作台模型未就绪" })

    // Only the authoritative validation projection can supply a preview.
    // Exact project path + ID + editing revision + binding/validation identity
    // distinguish sessions even when two projects reuse names or object IDs.
    readonly property string sourceRevisionKey: {
        const p = root.projectProjection.project || {}
        const pid = String((root.currentProject || {}).projectId || "")
        if (!pid || String(p.projectId || "") !== pid || root.editingRevision < 0
                || !root.projectFilePath || !root.validationFactKey)
            return ""
        return JSON.stringify([pid, root.projectFilePath, root.editingRevision, root.validationFactKey])
    }
    readonly property var currentInput: {
        if (!root.sourceRevisionKey) return null
        const p = root.projectProjection.project || {}
        const pages = []
        const pageIds = new Set()
        for (const sourcePage of (p.pages || [])) {
            if (!sourcePage || !sourcePage.id || pageIds.has(String(sourcePage.id))) return null
            pageIds.add(String(sourcePage.id))
            const items = []
            const ids = new Set()
            for (const item of (sourcePage.items || [])) {
                if (!item || !item.id || ids.has(String(item.id))) return null
                ids.add(String(item.id))
                // Projection only: retain actual page/object identity and
                // geometry, with no canvas loading or mutation.
                items.push({
                    id: String(item.id), pageId: String(sourcePage.id), type: String(item.type || ""),
                    label: String(item.label || ((item.properties || {}).title) || item.id),
                    assetId: String(item.assetId || ""), componentType: String(item.componentType || item.type || ""),
                    designerEntryUri: root.safePreviewEntry(item),
                    x: item.x, y: item.y, width: item.width, height: item.height,
                    componentProperties: item.properties || {},
                    bindingModels: item.bindingModels || []
                })
            }
            pages.push({ id: String(sourcePage.id), title: String(sourcePage.title || sourcePage.id),
                         width: sourcePage.width, height: sourcePage.height,
                         background: typeof sourcePage.background === "string" ? sourcePage.background
                             : (sourcePage.background || {}).color,
                         items: items })
        }
        const refs = (root.memberPresentationRefs || []).filter(function (ref) {
            return ref && String(ref.projectId || "") === String(p.projectId)
                && Number(ref.revision) === root.editingRevision && pageIds.has(String(ref.pageId || ""))
        })
        // Freeze identity/type/unit only. Actual tag values and qualities are
        // not an isolated simulation input, even when present in the document.
        const tags = (p.tags || []).map(t => ({id: String(t.id || ""), name: String(t.name || ""),
            dataType: String(t.dataType || ""), unit: String(t.unit || "")}))
        return { key: root.sourceRevisionKey, projectId: String(p.projectId), filePath: root.projectFilePath,
                 revision: root.editingRevision, validationKey: root.validationFactKey,
                 entryPageId: String(p.entryPageId || ""), pages: pages, memberRefs: refs, tags: tags }
    }
    readonly property string inputSignature: root.currentInput ? JSON.stringify(root.currentInput) : ""
    readonly property string selectedRevision: root.sourceRevisionKey
    readonly property var revisions: root.sourceRevisionKey ? [{
        id: root.sourceRevisionKey,
        label: (root.currentProject.name || "未命名工程") + " · 编辑修订 r" + root.editingRevision,
        state: root.previewModel.revisionState,
        note: root.previewModel.revisionNote
    }] : []
    property var runSnapshot: null
    property bool running: false
    property string invalidatedReason: ""
    property string selectedPageId: ""
    property string scenario: "normal"
    property string viewportPreset: "page"
    property int tickCount: 0
    property var liveValues: ({})
    readonly property var activeInput: root.running ? root.runSnapshot : root.currentInput
    readonly property var pageOptions: root.activeInput ? root.activeInput.pages : []
    readonly property var selectedPage: {
        const pages = root.pageOptions || []
        const id = root.selectedPageId || (root.activeInput && root.activeInput.entryPageId) || ""
        return pages.find(p => p.id === id) || (pages.length > 0 ? pages[0] : null)
    }
    readonly property string activePageId: root.selectedPage ? root.selectedPage.id : ""
    readonly property var canvasWidgets: root.selectedPage ? root.selectedPage.items : []
    readonly property string effectiveScenario: root.running ? root.runSnapshot.scenario : root.scenario
    readonly property string effectiveViewport: root.running ? root.runSnapshot.viewportPreset : root.viewportPreset
    readonly property bool canStart: root.simulationPreviewEnabled && !root.running
        && !root.projectionBlockReason && !!root.currentInput && root.currentInput.pages.length > 0
        && root.previewModel.eligible && root.previewModel.revisionState === "validated"

    // Built-in isolated renderers are known presentation-only QML. Do not
    // execute arbitrary project QML/Runtime entries in a simulation.
    function safePreviewEntry(item) {
        if (String(item.assetSource || "") === "project") return ""
        const kind = {
            "component.industrial.pump": "IndustrialPump", "component.industrial.metric-card": "IndustrialMetricCard",
            "component.industrial.status-light": "IndustrialStatusLight", "component.industrial.labeled-value": "IndustrialLabeledValue",
            "component.industrial.tank": "IndustrialTank", "component.industrial.valve": "IndustrialValve",
            "component.industrial.pipe": "IndustrialPipe"
        }[String(item.assetId || "")]
        if (!kind || (item.sourceVersion && item.sourceVersion !== "0.1.0")) return ""
        if (item.type && item.type !== kind && item.componentType !== kind) return ""
        const entry = "qrc:/huayan/designer/components/Hy" + kind + "Preview.qml"
        if (item.designerEntryUri && item.designerEntryUri !== entry) return ""
        return entry
    }
    function selectedRev() { return root.revisions.length ? root.revisions[0] : null }
    function selectPage(pageId) {
        if (!root.pageOptions.some(p => p.id === pageId)) return false
        root.selectedPageId = pageId
        return true
    }
    function startPreview() {
        if (!root.canStart || !root.inputSignature) return false
        // JSON copy, never an alias to current controller/overlay objects.
        const frozen = JSON.parse(root.inputSignature)
        frozen.scenario = root.scenario
        frozen.viewportPreset = root.viewportPreset
        root.runSnapshot = frozen
        root.invalidatedReason = ""
        root.tickCount = 0
        root.running = true
        root.fillSamples()
        simTimer.start()
        return true
    }
    function stopPreview(reason) {
        simTimer.stop()
        root.running = false
        root.runSnapshot = null
        root.liveValues = ({})
        root.tickCount = 0
        root.invalidatedReason = reason || ""
    }
    onInputSignatureChanged: {
        if (root.running) root.stopPreview(root.projectionBlockReason || "工程身份或编辑修订已变化，旧模拟结果已失效，请重新校验并启动")
        root.selectedPageId = ""
    }
    onProjectionBlockReasonChanged: {
        if (root.projectionBlockReason && root.running) root.stopPreview(root.projectionBlockReason)
    }
    onSimulationPreviewEnabledChanged: {
        if (!root.simulationPreviewEnabled && root.running)
            root.stopPreview("隔离模拟已禁用，旧模拟结果已清除")
    }
    onPreviewModelChanged: {
        if (root.running && !root.previewModel.eligible)
            root.stopPreview("当前校验结果不再有效，旧模拟结果已失效")
    }

    readonly property var _fallbackSimulate: function (sourceKey) {
        if (!sourceKey) return ""
        let h = 0
        const s = String(sourceKey)
        for (let i = 0; i < s.length; i++) h = (h * 31 + s.charCodeAt(i)) >>> 0
        return "模拟 " + (h % 100)
    }
    property var simulateValue: root._fallbackSimulate

    function sampleTag(ref, idOnly) {
        const tags = root.activeInput ? root.activeInput.tags : []
        if (!ref) return null
        const matches = tags.filter(t => t.id === ref || (!idOnly && t.name === ref))
        if (matches.length !== 1) return null
        const tag = matches[0]
        if (["double", "int", "bool", "string"].indexOf(tag.dataType) < 0) return null
        if (tag.id && tags.filter(t => t.id === tag.id).length !== 1) return null
        return tag
    }
    function sampleKey(tag) {
        return !tag ? "" : tag.id ? "point::" + tag.id : tag.name ? "tag::" + tag.name : ""
    }
    function sourceForKey(key) {
        if (key.indexOf("point::") === 0) return root.sampleTag(key.slice(7), true)
        if (key.indexOf("tag::") === 0) return root.sampleTag(key.slice(5), false)
        return null
    }
    function ordinaryKey(bm) {
        if (!bm || bm.enabled === false || !bm.sourceRef || !bm.targetProperty
                || (bm.sourceType && bm.sourceType !== "tag")
                || (bm.sourcePath && bm.sourcePath !== "value")
                || bm.transformExpression)
            return ""
        return root.sampleKey(root.sampleTag(String(bm.sourceRef), false))
    }
    function memberPointKey(ref) {
        return ref && ref.connectionId && ref.status !== "disabled"
            ? root.sampleKey(root.sampleTag(String(ref.pointId || ""), true)) : ""
    }
    function bindingRows(pageId) {
        const input = root.activeInput
        if (!input) return []
        const out = []
        for (const page of input.pages) {
            if (pageId && page.id !== pageId) continue
            for (const item of page.items) {
                for (const b of item.bindingModels || []) {
                    const key = root.ordinaryKey(b)
                    if (!key) continue
                    out.push({ pageId: page.id, objectId: item.id,
                               tag: String(b.sourceRef), key: key, simKey: key })
                }
                for (const ref of input.memberRefs || []) {
                    if (String(ref.pageId) !== page.id || String(ref.widgetId) !== item.id
                            || !ref.pointId || !ref.connectionId || ref.status === "disabled") continue
                    const key = root.memberPointKey(ref)
                    if (!key) continue
                    out.push({pageId: page.id, objectId: item.id,
                              tag: String(ref.targetProperty || "成员") + " · " + String(ref.pointId) + "（模拟）",
                              key: key, simKey: key})
                }
            }
        }
        return out
    }
    function generateSample(key, tick) {
        const source = root.sourceForKey(key)
        if (!source) return null
        // simulateValue is the local deterministic fixture generator, not a
        // parser of received field data. Derive one typed sample per source.
        const token = /^模拟 (\d+)$/.exec(String(root.simulateValue(key + "|" + tick, "")))
        if (!token) return null
        const n = Number(token[1])
        if (!Number.isFinite(n)) return null
        if (source.dataType === "bool") return n % 2 === 0
        if (source.dataType === "int") return n
        if (source.dataType === "string") return "模拟 " + n
        if (source.dataType !== "double") return null
        // These are isolated illustrative ranges only; no process limits or
        // actual readings are inferred. Unit comes from the frozen source.
        switch (source.unit) {
        case "MPa": return Number((0.4 + (n % 96) / 100).toFixed(2))
        case "m³/h": case "m3/h": return 18 + (n % 82)
        case "%": return n % 101
        case "℃": case "°C": return 20 + (n % 60)
        case "RPM": case "rpm": return 600 + n * 12
        default: return n / 10
        }
    }
    function fillSamples() {
        const next = {}
        if (root.running && root.effectiveScenario !== "missing") {
            const tick = root.effectiveScenario === "stale" ? 0 : root.tickCount
            for (const row of root.bindingRows())
                if (next[row.key] === undefined) next[row.key] = root.generateSample(row.key, tick)
        }
        root.liveValues = next
    }
    function hasSample(key) {
        return root.running && key && root.liveValues[key] !== undefined && root.liveValues[key] !== null
    }
    function simulatedPropertyValue(modelData, bm) {
        const key = String(bm.simKey || "") || root.ordinaryKey(bm)
        if (!root.hasSample(key)) return null
        const raw = root.liveValues[key]
        const target = String(bm.targetProperty || "")
        const finite = typeof raw === "number" && Number.isFinite(raw)
        // Do not derive a separate measurement or device state for each
        // target. Incompatible target types remain unobserved; all compatible
        // bindings consume one canonical source value.
        if (["isRunning", "hasAlarm", "on", "enabled", "showLabel", "emphasis"].indexOf(target) >= 0)
            return typeof raw === "boolean" ? raw : null
        if (["openPercent", "valveOpening", "opening", "level"].indexOf(target) >= 0)
            return finite && raw >= 0 && raw <= 100 ? raw : null
        if (target === "currentState") return finite && Number.isInteger(raw) && raw >= 0 && raw <= 3 ? raw : null
        if (["dischargePressure", "flowRate", "temperature", "rpm", "capacity"].indexOf(target) >= 0
                || target === "value" && modelData && modelData.assetId === "component.industrial.metric-card")
            return finite ? raw : null
        // Status values use the normal shared vocabulary; an arbitrary mock
        // text or out-of-range state is unknown, not synthesized as running.
        if (target === "state" || target === "status")
            return typeof raw === "string" || typeof raw === "boolean" || finite && (raw === 0 || raw === 1) ? raw : null
        return raw
    }
    function statusAwarePreview(modelData) {
        return ["component.industrial.pump", "component.industrial.valve",
                "component.industrial.tank", "component.industrial.status-light"].indexOf(
                    String((modelData || {}).assetId || "")) >= 0
    }
    function simulatedComponentProperties(modelData) {
        const out = Object.assign({}, (modelData && modelData.componentProperties) || {})
        if (root.running && root.statusAwarePreview(modelData)) {
            // Configuration examples are not observations. Only an eligible
            // canonical binding or member reference may populate sample facts.
            const asset = String(modelData.assetId || "")
            const fields = asset === "component.industrial.pump"
                ? ["isRunning", "hasAlarm", "dischargePressure", "flowRate", "rpm", "valveOpening"]
                : asset === "component.industrial.valve" ? ["openPercent", "hasAlarm"]
                : asset === "component.industrial.tank" ? ["level", "temperature", "hasAlarm"] : ["state"]
            for (const field of fields) out[field] = null
            if (asset === "component.industrial.pump") out.currentState = -1
            if (asset === "component.industrial.status-light") {
                out.status = "unknown"
                out.on = false
            }
        }
        const objectId = String((modelData && modelData.id) || "")
        const pageId = String((modelData && modelData.pageId) || root.activePageId)
        let simulated = 0
        for (const b of (modelData && modelData.bindingModels) || []) {
            if (b && b.targetProperty && b.enabled !== false) {
                const value = root.simulatedPropertyValue(modelData, b)
                out[b.targetProperty] = value
                if (value !== null && value !== undefined) ++simulated
            }
        }
        const refs = root.activeInput ? root.activeInput.memberRefs : []
        for (const ref of refs) {
            if (String(ref.pageId || "") !== pageId || String(ref.widgetId || "") !== objectId) continue
            const prop = String(ref.targetProperty || "")
            if (!prop) continue
            if (!ref.pointId || !ref.connectionId || ref.status === "disabled") {
                continue
            }
            const value = root.simulatedPropertyValue(modelData, {targetProperty: prop, simKey: root.memberPointKey(ref)})
            out[prop] = value
            if (value !== null && value !== undefined) ++simulated
        }
        if (root.running && root.statusAwarePreview(modelData)) {
            const observed = simulated > 0 && root.effectiveScenario !== "missing"
            out.tagFreshness = !observed ? "never-observed"
                : root.effectiveScenario === "stale" ? "stale" : "fresh"
            // This is the isolated sample channel, never the real connection.
            out.tagConnectivity = observed ? "connected" : "unknown"
        }
        return out
    }
    function hasUnsupportedInput(item) {
        if ((item.bindingModels || []).some(b => b && b.enabled !== false && !root.ordinaryKey(b))) return true
        const refs = root.activeInput ? root.activeInput.memberRefs : []
        return refs.some(ref => String(ref.pageId) === String(item.pageId)
            && String(ref.widgetId) === String(item.id) && ref.status !== "disabled"
            && !root.memberPointKey(ref))
    }
    function _canvasBounds() {
        const p = root.selectedPage || {}
        let x = Number(p.width) || 200, y = Number(p.height) || 150
        for (const w of root.canvasWidgets) {
            x = Math.max(x, (Number(w.x) || 0) + (Number(w.width) || 0))
            y = Math.max(y, (Number(w.y) || 0) + (Number(w.height) || 0))
        }
        return {width: x, height: y}
    }
    readonly property int replayWidth: root.effectiveViewport === "1280x720" ? 1280
        : root.effectiveViewport === "800x480" ? 800 : root._canvasBounds().width
    readonly property int replayHeight: root.effectiveViewport === "1280x720" ? 720
        : root.effectiveViewport === "800x480" ? 480 : root._canvasBounds().height

    Timer {
        id: simTimer
        interval: 800
        repeat: true
        onTriggered: {
            if (!root.running) return
            root.tickCount += 1
            root.fillSamples()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd + 6
        spacing: HyTokens.spaceMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "preview · 预览与仿真"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "运行已校验工程修订：固定工程输入、画面与点位来源，仅在隔离模拟中回放。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle {
                implicitWidth: runStateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.color: root.running ? HyTokens.stateGood : HyTokens.borderSubtleLight
                border.width: 1
                Text {
                    id: runStateText
                    anchors.centerIn: parent
                    text: root.running ? "隔离模拟运行中" : root.invalidatedReason ? "结果已失效" : "已停止"
                    color: root.running && root.effectiveScenario === "normal"
                        && Object.keys(root.liveValues).some(key => root.hasSample(key)) ? HyTokens.stateGood : HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 320
            spacing: HyTokens.spaceMd

            // ── 修订选择 ────────────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "工程修订投影"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: root.revisions
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            radius: HyTokens.radiusSm
                            color: modelData.id === root.selectedRevision ? HyTokens.selectionBackground : HyTokens.surfacePanel
                            border.color: modelData.id === root.selectedRevision ? HyTokens.brandPrimary : HyTokens.borderSubtleLight
                            border.width: 1
                            opacity: modelData.state === "rejected" && !HyTheme.isHighContrast ? 0.55 : 1.0
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: HyTokens.selectedForeground(modelData.id === root.selectedRevision, modelData.state === "validated" ? HyTokens.stateGood : HyTokens.stateCriticalRed)
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedRevision, HyTokens.textPrimary)
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 11
                                    }
                                    Text {
                                        text: modelData.note
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedRevision, HyTokens.textSecondary)
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    visible: modelData.state === "rejected"
                                    text: "不可用于预览"
                                    color: HyTokens.selectedForeground(modelData.id === root.selectedRevision, HyTokens.stateCriticalRed)
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.projectionBlockReason || root.invalidatedReason || (root.previewModel.reason || "")
                        visible: text.length > 0
                        color: HyTokens.stateWarning
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "工程文件：" + root.projectFilePath
                        elide: Text.ElideMiddle
                        font.pixelSize: 10
                        color: HyTokens.textSecondary
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "回放画面"; color: HyTokens.textPrimary }
                        ComboBox {
                            objectName: "previewPageSelector"
                            Layout.fillWidth: true
                            model: root.pageOptions
                            textRole: "title"
                            valueRole: "id"
                            currentIndex: root.pageOptions.findIndex(p => p.id === root.activePageId)
                            enabled: root.pageOptions.length > 0
                            onActivated: root.selectPage(String(currentValue))
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "窗口"; color: HyTokens.textPrimary }
                        ComboBox {
                            objectName: "previewViewportSelector"
                            Layout.fillWidth: true
                            model: [{label: "工程画面尺寸", key: "page"}, {label: "1280 × 720", key: "1280x720"},
                                    {label: "800 × 480", key: "800x480"}]
                            textRole: "label"
                            valueRole: "key"
                            currentIndex: root.viewportPreset === "1280x720" ? 1 : root.viewportPreset === "800x480" ? 2 : 0
                            enabled: !root.running
                            onActivated: root.viewportPreset = String(currentValue)
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "输入"; color: HyTokens.textPrimary }
                        ComboBox {
                            objectName: "previewScenarioSelector"
                            Layout.fillWidth: true
                            model: [{label: "正常模拟样本", key: "normal"}, {label: "无观测模拟", key: "missing"},
                                    {label: "陈旧模拟样本", key: "stale"}]
                            textRole: "label"
                            valueRole: "key"
                            currentIndex: root.scenario === "missing" ? 1 : root.scenario === "stale" ? 2 : 0
                            enabled: !root.running
                            onActivated: root.scenario = String(currentValue)
                        }
                    }
                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle {
                            implicitWidth: startBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyTokens.radiusSm
                            color: root.canStart ? HyTokens.brandPrimary : HyTokens.borderSubtleLight
                            Text {
                                id: startBtnText
                                anchors.centerIn: parent
                                text: root.simulationPreviewEnabled ? "启动预览" : "模拟预览已禁用"
                                color: HyTokens.textOnAccent
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                objectName: "previewSimulationStartButton"
                                anchors.fill: parent
                                enabled: root.canStart
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.startPreview()
                            }
                        }
                        Rectangle {
                            implicitWidth: stopBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.color: HyTokens.stateCriticalRed
                            border.width: 1
                            Text {
                                id: stopBtnText
                                anchors.centerIn: parent
                                text: "停止"
                                color: HyTokens.stateCriticalRed
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                objectName: "previewSimulationStopButton"
                                anchors.fill: parent
                                enabled: root.running
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.stopPreview("")
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 46
                        radius: HyTokens.radiusMd
                        color: HyTokens.surfacePanel
                        border.color: HyTokens.stateWarning
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "边界声明：预览/仿真在隔离投影中进行，使用模拟数据；它不连接现场设备，也不是生产 RuntimeSnapshot/RuntimePackage。"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: HyTokens.radiusMd
                        visible: !root.simulationPreviewEnabled
                        color: HyTokens.surfacePanel
                        border.color: HyTokens.stateCriticalRed
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "当前为离线只读模式：模拟预览不可用，且未接入现场设备 / RTDB。演示请保持「模拟预览」开启；发布时以真实 Tag/RTDB 适配器建立连接并完成真实接入，届时才会进入真实运行模式。"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            // ── 模拟运行态 ──────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 460
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "模拟运行态（隔离）"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Text {
                        visible: root.bindingRows(root.activePageId).length === 0
                        Layout.fillWidth: true
                        text: "当前选中画面没有可用模拟绑定。该画面的配置仍可核对，未支持或无数据不冒充实时样本。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: root.bindingRows(root.activePageId)
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            height: 56
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.color: HyTokens.borderSubtleLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.pageId + " / " + modelData.objectId + " · " + modelData.tag
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        text: root.hasSample(modelData.key) ? String(root.liveValues[modelData.key]) : "—"
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 16
                                        font.bold: true
                                    }
                                }
                                ColumnLayout {
                                    Layout.alignment: Qt.AlignVCenter
                                    spacing: 3
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.hasSample(modelData.key) && root.effectiveScenario === "normal" ? HyTokens.stateGood : HyTokens.textSecondary
                                        }
                                        Text {
                                            text: root.hasSample(modelData.key) && root.effectiveScenario === "normal" ? "good (sim)" : "unknown (sim)"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyTokens.brandPrimary : HyTokens.textSecondary
                                        }
                                        Text {
                                            text: root.hasSample(modelData.key) && root.effectiveScenario === "normal" ? "fresh (sim)"
                                                : root.hasSample(modelData.key) && root.effectiveScenario === "stale" ? "stale (sim)" : "never-observed"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: HyTokens.brandPrimaryDark
                                        }
                                        Text {
                                            text: "隔离源 · 无现场连接"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.running
                            ? "模拟步 " + root.tickCount + " · 固定输入条件：" + root.effectiveScenario
                            : "校验当前编辑修订后启动；停止或失效均清除样本。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // Real canonical page geometry is retained even for components not
        // supported by the isolated built-in renderer slice.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 400
            radius: HyTokens.radiusLg
            color: HyTokens.surfacePanelLight
            border.color: HyTokens.borderSubtleLight
            border.width: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                spacing: HyTokens.spaceSm
                Text {
                    text: (root.selectedPage ? root.selectedPage.title + " · " : "")
                        + "窗口 " + root.replayWidth + " × " + root.replayHeight
                        + (root.running ? " · 隔离模拟 " + root.effectiveScenario : " · 工程配置，未模拟")
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    visible: root.canvasWidgets.length === 0
                    text: "该真实工程画面没有图元"
                    color: HyTokens.textSecondary
                }
                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: root.replayWidth
                    contentHeight: root.replayHeight
                    Item {
                        width: root.replayWidth
                        height: root.replayHeight
                        clip: true
                        Rectangle {
                            width: root._canvasBounds().width
                            height: root._canvasBounds().height
                            color: root.selectedPage && root.selectedPage.background
                                ? root.selectedPage.background : HyTokens.surfacePanel
                            Repeater {
                                model: root.canvasWidgets
                                delegate: Item {
                                    required property var modelData
                                    objectName: "previewWidget-" + modelData.pageId + "-" + modelData.id
                                    x: modelData.x || 0
                                    y: modelData.y || 0
                                    width: modelData.width || 120
                                    height: modelData.height || 110
                                    DesignerComponents.HyComponentHost {
                                        anchors.fill: parent
                                        visible: !!modelData.designerEntryUri
                                        // A disabled simulation never switches
                                        // to a live runtime source.
                                        livePreview: false
                                        offlinePreview: root.running && (root.effectiveScenario === "missing"
                                            || (!root.statusAwarePreview(modelData) && (root.effectiveScenario === "stale"
                                                || root.hasUnsupportedInput(modelData))))
                                        componentMetadata: ({
                                            designerEntryUri: modelData.designerEntryUri,
                                            name: modelData.label,
                                            type: modelData.componentType
                                        })
                                        componentProperties: root.running
                                            ? root.simulatedComponentProperties(modelData)
                                            : modelData.componentProperties
                                        showBindingBadge: false
                                    }
                                    Text {
                                        anchors.top: parent.top
                                        anchors.right: parent.right
                                        visible: root.running && !!modelData.designerEntryUri && root.hasUnsupportedInput(modelData)
                                        text: "部分绑定或表达式不支持隔离模拟"
                                        color: HyTokens.stateCriticalRed
                                        font.pixelSize: 11
                                    }
                                    Rectangle {
                                        anchors.fill: parent
                                        visible: !modelData.designerEntryUri
                                        color: HyTokens.surfacePanel
                                        border.color: HyTokens.borderSubtleLight
                                        Text {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            wrapMode: Text.WordWrap
                                            text: modelData.label + " · 该图元尚不支持隔离回放"
                                            color: HyTokens.textSecondary
                                            font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
