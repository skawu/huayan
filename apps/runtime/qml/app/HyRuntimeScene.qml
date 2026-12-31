pragma ComponentBehavior: Bound

import QtQuick
import "../components" as RuntimeComponents
import "../../templates" as Templates
import "RuntimeTemplateResolver.js" as RuntimeTemplateResolver
import "BindingSpecBuilder.js" as BindingSpecBuilder
import "../../../common/qml/components/presentation/HyModernPresentation.js" as ModernPresentation

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: sceneRoot
    objectName: "runtimeScene"

    property var projectDocument: ({})
    readonly property var activeProjectModel: projectDocument && projectDocument.project ? projectDocument.project : projectDocument
    property bool validationMode: false
    property var currentPage: null
    // Stable native proof field: reading a QML "var" object as QVariantMap
    // depends on JS conversion, so expose the actually displayed page ID.
    readonly property string currentPageId: currentPage && currentPage.id
                                            ? String(currentPage.id) : ""
    property string currentPageTitle: currentPage && currentPage.title ? currentPage.title : ""
    property int widgetCount: currentPage && currentPage.items ? currentPage.items.length : 0
    readonly property bool hasProjectPages: !!(activeProjectModel && activeProjectModel.pages && activeProjectModel.pages.length > 0)
    readonly property bool hasCurrentPage: !!currentPage
    readonly property bool showingValidationLayout: validationMode && currentPage && (!currentPage.items || currentPage.items.length === 0)
    property real userZoom: 1.0
    property real panX: 0
    property real panY: 0
    // #1177 阶段②诚实合规：最近一次源/会话连接态（TagConnectivity 整数值），
    // 由 tagSignalSourceRef.sourceConnectivityChanged 更新；驱动断连诚实呈现。
    property int sourceConnectivity: 0
    // Native composition-root flag, never sourced from the project document.
    readonly property bool modernMockBackendActive:
        (typeof runtimeMockTagBackendActive !== "undefined") && runtimeMockTagBackendActive === true
    onModernMockBackendActiveChanged: {
        for (const widget of runtimeWidgets || []) {
            if (widget && (widget.modernPresentationKind === "metric-readout" || widget.modernPresentationKind === "state-badge"))
                refreshBoundTagState(widget)
        }
    }
    readonly property var tagSignalSourceRef: (typeof runtimeDataBridge !== "undefined" && runtimeDataBridge)
                                              ? runtimeDataBridge
                                              : ((typeof tagManager !== "undefined" && tagManager) ? tagManager : null)
    readonly property var tagServiceRef: tagSignalSourceRef
                                         ? tagSignalSourceRef
                                         : ({
                                               hasTag: function() { return false },
                                               getTagValue: function() { return 0 },
                                               updateTagValue: function() {}
                                           })
    readonly property var widgetCatalogRef: (typeof widgetFactory !== "undefined" && widgetFactory)
                                            ? widgetFactory
                                            : ({
                                                  widgetMeta: function() { return null },
                                                  componentMetadata: function() { return ({}) }
                                              })
    readonly property var actionExecutorRef: (typeof actionExecutor !== "undefined" && actionExecutor)
                                             ? actionExecutor
                                             : null
    readonly property var flowRuntimeRef: (typeof flowRuntime !== "undefined" && flowRuntime)
                                          ? flowRuntime
                                          : null
    property color pageColor: {
        if (currentPage && currentPage.background && currentPage.background.color) {
            return currentPage.background.color
        }
        return tokens.pageSurfaceDeep
    }
    readonly property color themeBase: tokens.pageSurfaceDeep
    readonly property color themeSurface: tokens.colorBgBase
    readonly property color themeSurfaceAlt: tokens.pageSurfaceRaised
    readonly property color themeSurfaceDeep: tokens.pageSurfaceDeep
    readonly property color themeLine: tokens.pageSurfacePanelRaised
    readonly property color themeSoftLine: tokens.colorBorderSoft
    readonly property color themeAccent: tokens.pageAccentCyan
    readonly property color themeAccentSoft: tokens.colorBgPanelAlt
    readonly property color themeSuccess: tokens.pageSuccess
    readonly property color themeWarning: tokens.pageWarning
    readonly property color themeDanger: tokens.pageDangerSoft
    readonly property color themeText: tokens.pageTextPrimary
    readonly property color themeMuted: tokens.pageTextMuted

    property real designWidth: 1280
    property real designHeight: 720

    readonly property real fitScale: Math.min(
        Math.max(sceneViewport.width, 0) / Math.max(sceneRoot.designWidth, 1),
        Math.max(sceneViewport.height, 0) / Math.max(sceneRoot.designHeight, 1)
    )
    readonly property real stageScale: fitScale * userZoom
    readonly property real viewportWidth: Math.max(sceneRoot.designWidth * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 320 : 0)
    readonly property real viewportHeight: Math.max(sceneRoot.designHeight * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 200 : 0)
    readonly property real viewportX: (sceneViewport.width - sceneRoot.viewportWidth) / 2 + panX
    readonly property real viewportY: (sceneViewport.height - sceneRoot.viewportHeight) / 2 + panY
    readonly property string currentValidationTemplateKey: sceneRoot.validationTemplateKey(sceneRoot.currentPage)
    readonly property Component currentValidationTemplate: sceneRoot.validationTemplateComponentByKey(sceneRoot.currentValidationTemplateKey)

    property var runtimeWidgets: []
    // The canonical C++ view supplies topology only for declared process
    // edges. This presentation is derived again from ACTUAL instantiated
    // widget bounds; it never turns into a live data or execution path.
    property var processTopologyLayer: null
    readonly property var processTopologyPresentation: resolveProcessTopology()
    readonly property int processTopologyRenderedCount: processTopologyLayer
        ? processTopologyLayer.paintedEdgeCount : 0
    readonly property int processTopologyDeclaredCount: processTopologyPresentation.declaredCount
    readonly property int processTopologyErrorCount: processTopologyPresentation.diagnostics.length

    property var bindingTargetsByTag: ({})
    // Derived (non-persistent) sourceRef -> widget quality/freshness links.
    property var boundQualityTagsByWidget: ({})
    property var widgetById: ({})
    // GUI proof records the canonical observation sequence that was actually
    // applied to an instantiated visual binding. Backend-only sample arrival
    // is NOT evidence that the UI ever displayed the new value.
    property var lastAppliedLiveSequenceByTag: ({})
    property string selectedPageId: ""

    function updateCurrentPage() {
        currentPage = null
        designWidth = 1280
        designHeight = 720

        if (!activeProjectModel || !activeProjectModel.pages || activeProjectModel.pages.length === 0) {
            clearScene()
            return
        }

        const requestedPageId = selectedPageId || activeProjectModel.entryPageId || ""
        currentPage = findPageById(requestedPageId)
        if (!currentPage) {
            currentPage = activeProjectModel.pages[0]
        }
        // Sidebar and scene use the same current document's actual page.
        selectedPageId = currentPage && currentPage.id ? String(currentPage.id) : ""

        if (currentPage && currentPage.width > 0) {
            designWidth = currentPage.width
        } else if (activeProjectModel && activeProjectModel.designResolution && activeProjectModel.designResolution.width > 0) {
            designWidth = activeProjectModel.designResolution.width
        }

        if (currentPage && currentPage.height > 0) {
            designHeight = currentPage.height
        } else if (activeProjectModel && activeProjectModel.designResolution && activeProjectModel.designResolution.height > 0) {
            designHeight = activeProjectModel.designResolution.height
        }

        resetView()
        rebuildScene()
    }

    function findPageById(pageId) {
        if (!activeProjectModel || !activeProjectModel.pages || !pageId) {
            return null
        }

        let found = null
        for (let i = 0; i < activeProjectModel.pages.length; ++i) {
            const page = activeProjectModel.pages[i]
            if (page.id === pageId) {
                if (found) return null // an ambiguous stable identity is not a valid target
                found = page
            }
        }

        return found
    }

    function selectPage(pageId) {
        if (!pageId || !findPageById(pageId)) {
            console.warn("Unknown runtime page", pageId)
            return false
        }

        selectedPageId = pageId
        updateCurrentPage()
        // The renderer must actually have the requested page. This return
        // value is also consumed by the native screenshot/visual-proof path:
        // invoking a method is not proof that navigation succeeded.
        return !!(currentPage && currentPage.id === pageId)
    }

    function clearScene() {
        if (processTopologyLayer) {
            processTopologyLayer.destroy()
            processTopologyLayer = null
        }
        for (let i = 0; i < runtimeWidgets.length; ++i) {
            const widget = runtimeWidgets[i]
            if (widget) {
                if (actionExecutorRef) {
                    actionExecutorRef.unregisterActions(widget)
                }
                widget.destroy()
            }
        }
        runtimeWidgets = []
        bindingTargetsByTag = ({})
        boundQualityTagsByWidget = ({})
        widgetById = ({})
        lastAppliedLiveSequenceByTag = ({})
    }

    function zoomIn() {
        userZoom = Math.min(4.0, userZoom + 0.1)
    }

    function zoomOut() {
        userZoom = Math.max(0.4, userZoom - 0.1)
    }

    function panBy(dx, dy) {
        panX += dx
        panY += dy
    }

    function resetView() {
        userZoom = 1.0
        panX = 0
        panY = 0
    }

    function validationTemplateKey(pageData) {
        return RuntimeTemplateResolver.resolveTemplateKey(pageData)
    }

    function validationTemplateComponentByKey(templateKey) {
        if (templateKey === "video-p0") {
            return videoP0TemplateComponent
        }
        if (templateKey === "overview-p0") {
            return overviewP0TemplateComponent
        }
        if (templateKey === "overview") {
            return overviewTemplateComponent
        }
        if (templateKey === "video") {
            return videoTemplateComponent
        }
        if (templateKey === "detail") {
            return detailTemplateComponent
        }
        if (templateKey === "process") {
            return processTemplateComponent
        }
        return processTemplateComponent
    }

    function applyPropertyMap(target, propertyMap) {
        if (!propertyMap || !target) {
            return
        }

        // B3 (PR #3097): a canonical .hy widget may carry design-time-only fields
        // (e.g. title / unitName) that a given Runtime component does not declare.
        // Blind assignment throws once per field per repaint and floods the log,
        // while pretending the value was rendered. Apply ONLY declared properties
        // and surface unconsumed fields as ONE honest, non-spamming diagnostic.
        const unconsumed = []
        for (let key in propertyMap) {
            if (!(key in target)) {
                unconsumed.push(key)
                continue
            }
            try {
                target[key] = propertyMap[key]
            } catch (error) {
                console.warn("Failed to apply widget property", key, error)
            }
        }
        if (unconsumed.length > 0) {
            console.warn("Runtime widget has no declared property for design-time field(s):",
                         unconsumed.join(", "))
        }
    }

    function mergePropertyMaps(baseMap, overrideMap) {
        const merged = ({})

        if (baseMap) {
            for (let baseKey in baseMap) {
                merged[baseKey] = baseMap[baseKey]
            }
        }

        if (overrideMap) {
            for (let overrideKey in overrideMap) {
                merged[overrideKey] = overrideMap[overrideKey]
            }
        }

        return merged
    }

    // #1177 阶段②诚实合规：用 canonical getTagInfo 填充每控件的 新鲜度/质量，
    // 使 无样本/陈旧 不被误读为实时 Good（修复此前 tagQuality 恒为默认 0=Good 的缺口）。
    function applyTagState(target) {
        if (!target) return
        const info = target.tagName && tagSignalSourceRef
            && typeof tagSignalSourceRef.getTagInfo === "function"
            ? tagSignalSourceRef.getTagInfo(target.tagName) : null
        if (!info || Object.keys(info).length === 0) {
            if ("tagFreshness" in target) target.tagFreshness = "never-observed"
            if ("tagQuality" in target) target.tagQuality = 2
            if ("tagConnectivity" in target) target.tagConnectivity = "unknown"
            return
        }
        if ("tagFreshness" in target) {
            const freshness = String(info.freshness || "").toLowerCase()
            target.tagFreshness = freshness === "fresh" || freshness === "stale"
                ? freshness : "never-observed"
        }
        if ("tagQuality" in target) {
            const sq = (info.sampleQuality || "").toString().toLowerCase()
            // Explicit Good is the ONLY value allowed to light a Good indicator.
            // Missing / malformed / never-observed sample quality is Unknown,
            // not Good. Preserve a genuine Bad as Bad, all other unknowns as
            // Uncertain, independent of the freshness/connection axis.
            target.tagQuality = sq === "good" ? 0 : sq === "bad" ? 1 : 2
        }
        // 连接轴独立传递（TagConnectivity 字符串），不得与质量/新鲜度互相代替。
        // 图元据此区分「离线」「重连后尚未取得新样本」。
        if ("tagConnectivity" in target) {
            const connectivity = String(info.connectivity || "").toLowerCase()
            target.tagConnectivity = connectivity === "error" ? "disconnected"
                : ["connected", "disconnected", "connecting"].indexOf(connectivity) >= 0
                    ? connectivity : "unknown"
        }
    }

    // Widgets bind by bindingModels.sourceRef, often without a tagName property.
    // Aggregate all bound sources conservatively: missing/stale/Bad must not
    // turn a derived widget into an apparently live Good reading.
    function refreshBoundTagState(target) {
        if (!target) return
        const tags = boundQualityTagsByWidget[target.objectName] || []
        const modern = target.modernPresentationKind === "metric-readout" || target.modernPresentationKind === "state-badge"
        if (tags.length === 0) {
            if (modern) target.tagObservationOrigin = ModernPresentation.originForSamples([], modernMockBackendActive)
            applyTagState(target)
            return
        }
        if ("bindingEvaluationFailed" in target) {
            // Evaluation failure is not a Bad sample; preserve the source axes.
            target.bindingEvaluationFailed = tags.some(function (tag) {
                return (bindingTargetsByTag[tag] || []).some(function (entry) {
                    return entry.target === target && entry.evaluationFailed
                })
            })
        }
        if (!("tagFreshness" in target) && !("tagQuality" in target)
                && !("tagConnectivity" in target)) return
        let neverObserved = false
        let stale = false
        let anyBad = false
        let uncertain = false
        let anyOffline = false
        let allConnected = true
        let anyConnecting = false
        let anyUnknown = false
        const observations = []
        for (const tagName of tags) {
            const info = tagSignalSourceRef
                && typeof tagSignalSourceRef.getTagInfo === "function"
                ? tagSignalSourceRef.getTagInfo(tagName) : null
            if (modern) observations.push(info)
            const freshness = info && info.freshness ? String(info.freshness).toLowerCase() : ""
            if (freshness === "stale") stale = true
            else if (freshness !== "fresh") neverObserved = true
            const quality = info && info.sampleQuality
                ? String(info.sampleQuality).toLowerCase() : ""
            if (quality === "bad") anyBad = true
            else if (quality !== "good") uncertain = true
            const conn = info && info.connectivity ? String(info.connectivity).toLowerCase() : "unknown"
            if (conn === "disconnected" || conn === "error") anyOffline = true
            if (conn !== "connected") allConnected = false
            if (conn === "connecting") anyConnecting = true
            else if (conn !== "connected" && conn !== "disconnected" && conn !== "error") anyUnknown = true
        }
        if (modern) target.tagObservationOrigin = ModernPresentation.originForSamples(observations, modernMockBackendActive)
        if ("tagFreshness" in target)
            target.tagFreshness = neverObserved ? "never-observed" : stale ? "stale" : "fresh"
        if ("tagQuality" in target)
            target.tagQuality = anyBad ? 1 : uncertain ? 2 : 0
        // 连接轴独立投影；「重连后尚未取得新样本」= stale + connected，靠双轴区分而非伪造 Good。
        if ("tagConnectivity" in target) {
            target.tagConnectivity = anyOffline ? "disconnected"
                : allConnected ? "connected" : anyUnknown ? "unknown" : anyConnecting ? "connecting" : "unknown"
        }
    }

    // State notifications do not evaluate or write a new value, nor advance
    // per-binding evidence. Refresh each affected widget once, retaining the
    // explicit-binding precedence over the legacy tagName projection.
    function refreshStateForTag(name) {
        const targets = bindingTargetsByTag[name] || []
        const refreshed = []
        for (const entry of targets) {
            const target = entry && entry.target
            if (!target || refreshed.indexOf(target) >= 0) continue
            refreshed.push(target)
            refreshBoundTagState(target)
        }
        for (const widget of runtimeWidgets) {
            if (widget && widget.tagName === name
                    && (boundQualityTagsByWidget[widget.objectName] || []).length === 0
                    && refreshed.indexOf(widget) < 0) {
                refreshed.push(widget)
                refreshBoundTagState(widget)
            }
        }
    }

    function syncTagValue(target) {
        refreshBoundTagState(target)
        if (!target || !target.tagName || !tagServiceRef || !("tagValue" in target)) {
            return
        }

        // Explicit project bindings own the value and its state. The old
        // tagName/tagValue pair is only a compatibility path for unbound widgets.
        if ((boundQualityTagsByWidget[target.objectName] || []).length > 0) return
        if (tagServiceRef.hasTag(target.tagName)) {
            target.tagValue = tagServiceRef.getTagValue(target.tagName)
        }
    }

    // 归一化/元数据/转换/装配逻辑已抽到 BindingSpecBuilder.js（单一事实源，可无头测试）。

    function resolveRuntimeBindingValue(bindingSpec) {
        if (!bindingSpec || !bindingSpec.tag || !tagServiceRef || !tagServiceRef.hasTag(bindingSpec.tag)) {
            return undefined
        }

        if (tagSignalSourceRef && typeof tagSignalSourceRef.readTagValue === "function") {
            return tagSignalSourceRef.readTagValue(
                        bindingSpec.tag,
                        bindingSpec.sourcePath || "value",
                        null)
        }

        // Without a path-aware authority, only the actual value may be read.
        if (bindingSpec.sourcePath && bindingSpec.sourcePath !== "value") return undefined
        return tagServiceRef.getTagValue(bindingSpec.tag)
    }

    // RuntimePackage projection already rejects transformExpression outside
    // the approved subset (FormalRuntimeProjection.h). The QML evaluator must
    // enforce the SAME grammar: value / literals / arithmetic / comparisons /
    // ternary / Number(value).toFixed(n), and nothing else. Otherwise a
    // crafted project document could use `new Function` to reach QML context
    // properties (tag service, action executor, ...).
    function isApprovedTransformExpression(expression) {
        if (typeof expression !== "string" || expression.length === 0 || expression.length > 512) {
            return false
        }

        var tokens = []
        var i = 0
        function isDigit(ch) { return ch >= "0" && ch <= "9" }
        function isIdentStart(ch) { return /[A-Za-z_$]/.test(ch) }
        function isIdentPart(ch) { return /[A-Za-z0-9_$]/.test(ch) }
        function isSpace(ch) { return /\s/.test(ch) }

        while (i < expression.length) {
            if (tokens.length >= 128) return false
            const c = expression.charAt(i)
            if (isSpace(c)) { i++; continue }
            if (isIdentStart(c)) {
                const start = i++
                while (i < expression.length && isIdentPart(expression.charAt(i))) i++
                tokens.push({kind: "id", text: expression.slice(start, i)})
                continue
            }
            if (isDigit(c) || (c === "." && i + 1 < expression.length && isDigit(expression.charAt(i + 1)))) {
                const start = i
                if (c === ".") i++
                while (i < expression.length && isDigit(expression.charAt(i))) i++
                if (i < expression.length && expression.charAt(i) === ".") {
                    i++
                    if (i >= expression.length || !isDigit(expression.charAt(i))) return false
                    while (i < expression.length && isDigit(expression.charAt(i))) i++
                }
                if (i < expression.length && (expression.charAt(i) === "e" || expression.charAt(i) === "E")) {
                    i++
                    if (i < expression.length && (expression.charAt(i) === "+" || expression.charAt(i) === "-")) i++
                    if (i >= expression.length || !isDigit(expression.charAt(i))) return false
                    while (i < expression.length && isDigit(expression.charAt(i))) i++
                }
                tokens.push({kind: "num", text: expression.slice(start, i)})
                continue
            }
            if (c === "\"" || c === "'") {
                const quote = c
                i++
                let closed = false
                while (i < expression.length) {
                    const ch = expression.charAt(i++)
                    if (ch === "\\") {
                        if (i >= expression.length) return false
                        i++
                        continue
                    }
                    if (ch === "\n" || ch === "\r") return false
                    if (ch === quote) { closed = true; break }
                }
                if (!closed) return false
                tokens.push({kind: "str"})
                continue
            }
            const three = expression.substr(i, 3)
            if (three === "===" || three === "!==") {
                tokens.push({kind: "op", text: three})
                i += 3
                continue
            }
            const two = expression.substr(i, 2)
            if (two === "==" || two === "!=") {
                tokens.push({kind: "op", text: two})
                i += 2
                continue
            }
            if ("?:+-*/!().".indexOf(c) !== -1) {
                tokens.push({kind: "op", text: c})
                i++
                continue
            }
            return false
        }
        tokens.push({kind: "end"})

        let pos = 0
        function current() { return tokens[pos] }
        function isOp(op) { return current().kind === "op" && current().text === op }
        function isIdent(id) { return current().kind === "id" && current().text === id }
        function next() { if (current().kind !== "end") pos++ }
        function take(op) { if (!isOp(op)) return false; next(); return true }
        function parseExpression() { return parseTernary() }
        function parseTernary() {
            if (!parseEquality()) return false
            if (!take("?")) return true
            if (!parseExpression()) return false
            if (!take(":")) return false
            return parseExpression()
        }
        function parseEquality() {
            if (!parseAdditive()) return false
            while (isOp("===") || isOp("!==") || isOp("==") || isOp("!=")) {
                next()
                if (!parseAdditive()) return false
            }
            return true
        }
        function parseAdditive() {
            if (!parseMultiplicative()) return false
            while (isOp("+") || isOp("-")) {
                next()
                if (!parseMultiplicative()) return false
            }
            return true
        }
        function parseMultiplicative() {
            if (!parseUnary()) return false
            while (isOp("*") || isOp("/")) {
                next()
                if (!parseUnary()) return false
            }
            return true
        }
        function parseUnary() {
            if (isOp("!") || isOp("-")) { next(); return parseUnary() }
            return parsePrimary()
        }
        function parseToFixed() {
            if (!isIdent("Number")) return false
            next()
            if (!take("(") || !isIdent("value")) return false
            next()
            if (!take(")") || !take(".") || !isIdent("toFixed")) return false
            next()
            if (!take("(") || current().kind !== "num") return false
            const digits = current().text
            if (digits.length === 0 || digits.length > 3 || !/^[0-9]+$/.test(digits)) return false
            if (parseInt(digits, 10) > 100) return false
            next()
            return take(")")
        }
        function parsePrimary() {
            if (take("(")) {
                if (!parseExpression()) return false
                return take(")")
            }
            if (isIdent("value") || isIdent("true") || isIdent("false") || isIdent("null")) {
                next()
                return true
            }
            if (isIdent("Number")) return parseToFixed()
            if (current().kind === "num" || current().kind === "str") {
                next()
                return true
            }
            return false
        }
        return parseExpression() && current().kind === "end"
    }

    // True means the source value reached the target, not a presentation fallback.
    function applyBindingValue(target, propertyName, bindingSpec, rawValue) {
        if (!target || !(propertyName in target)) return false
        const valueType = bindingSpec ? bindingSpec.valueType : undefined
        try {
            if (rawValue === undefined || rawValue === null) throw new Error("binding source unavailable")
            let value = rawValue
            if (bindingSpec && bindingSpec.transformExpression) {
                const expr = String(bindingSpec.transformExpression)
                if (!isApprovedTransformExpression(expr))
                    throw new Error("transform outside approved subset")
                value = (new Function("value", "return (" + expr + ");"))(rawValue)
            }
            value = BindingSpecBuilder.convertBindingValue(value, valueType)
            if (value === undefined || value === null)
                throw new Error("binding result cannot be converted")
            target[propertyName] = value
            if (bindingSpec && bindingSpec.fromStructuredModel)
                console.log("Structured binding executed", target.objectName, propertyName, String(target[propertyName]))
            return true
        } catch (error) {
            console.warn("Failed to evaluate binding", propertyName, error)
            // Failure-aware components keep their last observation and display
            // the explicit evaluation diagnostic. Legacy targets may use their
            // configured presentation fallback, but it is never a live proof.
            if (!("bindingEvaluationFailed" in target) && bindingSpec && bindingSpec.fallback !== undefined) {
                try {
                    const fallback = BindingSpecBuilder.convertBindingValue(bindingSpec.fallback, valueType)
                    if (fallback !== undefined && fallback !== null)
                        target[propertyName] = fallback
                } catch (fallbackError) {
                    console.warn("Failed to apply binding fallback", propertyName, fallbackError)
                }
            }
            return false
        }
    }

    function evaluateBoundTarget(entry) {
        if (!entry || !entry.target) return false
        entry.appliedLiveSequence = 0
        const value = resolveRuntimeBindingValue(entry.bindingSpec)
        // New direct numeric readout never coerces false, strings or a missing value to a measured zero.
        const strictReadout = entry.target.modernPresentationKind === "metric-readout" && entry.propertyName === "value"
        const strictState = (entry.target.modernPresentationKind === "state-badge" && entry.propertyName === "state")
            || (entry.target.modernPresentationKind === "metric-readout" && entry.propertyName === "status")
        const applied = (!strictReadout || (typeof value === "number" && Number.isFinite(value)))
            && (!strictState || typeof value === "string")
            && applyBindingValue(entry.target, entry.propertyName, entry.bindingSpec, value)
        entry.evaluationFailed = !applied
        if (!applied || !tagSignalSourceRef || typeof tagSignalSourceRef.getTagInfo !== "function")
            return applied
        const info = tagSignalSourceRef.getTagInfo(entry.bindingSpec.tag)
        if (!info || info.source !== "mqtt" || info.observation !== "observed"
            || info.freshness !== "fresh")
            return applied
        const sequence = Number(info.sequence)
        if (Number.isFinite(sequence) && sequence > 0) {
            entry.appliedLiveSequence = sequence
            lastAppliedLiveSequenceByTag[entry.bindingSpec.tag] = sequence
        }
        return applied
    }

    // Invoked only by the opt-in native live-screenshot evidence gate.
    // Proves the SAME observed sequence reached a visible, instantiated
    // property on this actual page. Static project fallbacks and prior
    // page bindings cannot satisfy this predicate.
    function renderedLiveTagMatches(tagName, expectedValue, observedSequence) {
        const sequence = Number(observedSequence)
        if (!hasCurrentPage || !Number.isFinite(sequence) || sequence <= 0
            || lastAppliedLiveSequenceByTag[tagName] !== sequence)
            return false
        const targets = bindingTargetsByTag[tagName] || []
        for (let i = 0; i < targets.length; ++i) {
            const b = targets[i]
            if (!b || b.evaluationFailed || b.appliedLiveSequence !== sequence
                || !b.target || runtimeWidgets.indexOf(b.target) < 0
                || !(b.propertyName in b.target) || !b.target.visible)
                continue
            const actual = Number(b.target[b.propertyName])
            if (Number.isFinite(actual) && Math.abs(actual - Number(expectedValue)) <= 0.000001)
                return true
        }
        return false
    }

    function registerBindings(target, itemData, componentMeta) {
        const bindingMap = BindingSpecBuilder.bindingMapFromModels(itemData)
        if (!target || !itemData || !bindingMap) {
            return
        }

        for (let propertyName in bindingMap) {
            if (!(propertyName in target)) {
                continue
            }

            const bindingSpec = BindingSpecBuilder.buildBindingSpec(bindingMap[propertyName], propertyName, componentMeta)
            if (!bindingSpec || bindingSpec.kind !== "tag" || !bindingSpec.tag) {
                continue
            }

            // Record which properties are genuinely bound by this project.
            // Components such as HyPump use this to distinguish an unbound
            // configured default from an actual device measurement.
            if ("boundProperties" in target) {
                const bound = Object.assign({}, target.boundProperties || ({}))
                bound[propertyName] = true
                target.boundProperties = bound
            }

            if (!bindingTargetsByTag[bindingSpec.tag]) {
                bindingTargetsByTag[bindingSpec.tag] = []
            }

            const entry = {
                target: target,
                propertyName: propertyName,
                bindingSpec: bindingSpec,
                evaluationFailed: true,
                appliedLiveSequence: 0
            }
            bindingTargetsByTag[bindingSpec.tag].push(entry)
            if (target.objectName) {
                const sources = boundQualityTagsByWidget[target.objectName] || []
                if (sources.indexOf(bindingSpec.tag) < 0) sources.push(bindingSpec.tag)
                boundQualityTagsByWidget[target.objectName] = sources
            }

            // Scene-owned bindings have one writer for both identity and
            // transformed values. FlowRuntime/BindingEngine remains available
            // to its other clients but must not register these same properties:
            // its independent refresh could overwrite a converted value or an
            // unavailable presentation before/after this scene's evaluation.
            evaluateBoundTarget(entry)
        }
        refreshBoundTagState(target)
    }

    Component {
        id: rejectedModernPresentation
        Rectangle {
            property string detail: "工业表现图元不可用"
            color: ModernPresentation.palette("graphite").surface
            border.color: ModernPresentation.palette("graphite").critical
            border.width: 2
            Text {
                anchors.fill: parent; anchors.margins: 6
                text: parent.detail
                color: ModernPresentation.palette("graphite").critical
                font.pixelSize: 15
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
    function showModernRejection(itemData) {
        const stage = sceneViewport.runtimeStageHost ? sceneViewport.runtimeStageHost : sceneRoot
        const errorVisual = rejectedModernPresentation.createObject(stage, {
            objectName: "modernAssetRejected-" + String(itemData.id || ""),
            x: itemData.x || 0, y: itemData.y || 0, z: itemData.zIndex || 0,
            width: itemData.width || 184, height: itemData.height || 52,
            visible: itemData.visible !== false,
            detail: "工业表现图元不可用 · 身份或版本未验证"
        })
        // Do not expose a rejected identity to actions or register bindings.
        if (errorVisual) runtimeWidgets.push(errorVisual)
    }
    function createRuntimeWidget(itemData) {
        const catalog = widgetCatalogRef || null
        const componentMeta = catalog && catalog.componentMetadata ? catalog.componentMetadata(itemData.type) : ({})
        const meta = catalog && catalog.widgetMeta ? catalog.widgetMeta(itemData.type) : null
        const modern = ModernPresentation.identity(itemData.type, itemData.assetId)
        if (modern && (!ModernPresentation.runtimeItemMatches(modern, itemData, componentMeta)
                || !ModernPresentation.safeProperties(modern, itemData.properties)
                || !ModernPresentation.directReadOnlyBindings(modern, itemData))) {
            console.warn("Modern presentation identity or renderer unavailable", itemData.id)
            showModernRejection(itemData)
            return
        }
        const resolvedProperties = mergePropertyMaps(componentMeta && componentMeta.defaultProperties ? componentMeta.defaultProperties : null,
                                                    itemData && itemData.properties ? itemData.properties : null)
        let widget = null

        const stageHost = sceneViewport.runtimeStageHost ? sceneViewport.runtimeStageHost : sceneRoot

        if (componentMeta && componentMeta.runtimeEntry) {
            const component = Qt.createComponent("qrc:/" + componentMeta.runtimeEntry)
            if (component.status === Component.Ready) {
                widget = component.createObject(stageHost)
            } else {
                console.warn("Failed to load runtime entry", componentMeta.runtimeEntry, component.errorString())
            }
        }

        if (!widget) {
            if (modern) {
                console.warn("Modern presentation renderer failed; no fallback", itemData.id)
                showModernRejection(itemData)
                return
            }
            if (!meta || !meta.moduleUri || !meta.qmlTypeName) {
                console.warn("No widget meta for type", itemData.type)
                return
            }

            const qmlSource =
                "import QtQuick\n" +
                "import " + meta.moduleUri + "\n" +
                meta.qmlTypeName + " {}"

            widget = Qt.createQmlObject(qmlSource, stageHost, itemData.id || itemData.type)
        }

        widget.objectName = itemData.id || ""
        widget.x = itemData.x || 0
        widget.y = itemData.y || 0
        widget.z = itemData.zIndex !== undefined ? itemData.zIndex : 0
        widget.visible = itemData.visible !== false
        widget.width = itemData.width || meta.defaultWidth || widget.width
        widget.height = itemData.height || meta.defaultHeight || widget.height
        if ("theme" in widget) {
            widget.theme = sceneRoot
        }
        applyPropertyMap(widget, resolvedProperties)
        // Even a widget with ZERO bindingModels is a Runtime widget, not a
        // Designer preview. Seed an explicit empty binding context so unbound
        // configured values cannot masquerade as observed measurements.
        if ("boundProperties" in widget)
            widget.boundProperties = ({})
        if (itemData.id) {
            widgetById[itemData.id] = widget
        }
        if (!modern) registerActions(widget, itemData, componentMeta)
        registerBindings(widget, itemData, componentMeta)
        syncTagValue(widget)
        runtimeWidgets.push(widget)
    }

    function normalizeActionList(actionValue) {
        if (!actionValue) {
            return []
        }

        // QML may expose a QVariantList as a sequence proxy rather than a
        // JavaScript Array. Do not merge that proxy as one action spec: the
        // component's metadata default could otherwise replace its actual type.
        if (Array.isArray(actionValue)
                || (typeof actionValue === "object" && Number.isInteger(actionValue.length)
                    && actionValue.length >= 0 && !actionValue.type && !actionValue.actionType)) {
            return actionValue
        }

        if (typeof actionValue === "object") {
            return [actionValue]
        }

        return []
    }

    function actionMapFromModels(itemData) {
        const actionModels = itemData && itemData.actionModels ? itemData.actionModels : []
        if (!actionModels || actionModels.length === 0) {
            return itemData && itemData.actions ? itemData.actions : null
        }

        const actionMap = ({})
        for (let i = 0; i < actionModels.length; ++i) {
            const actionModel = actionModels[i]
            if (!actionModel || !actionModel.trigger
                    || (actionModel.enabled !== undefined && actionModel.enabled !== true)) {
                continue
            }

            if (!actionMap[actionModel.trigger]) {
                actionMap[actionModel.trigger] = []
            }

            const actionSpec = Object.assign({}, actionModel.parameters || {})
            // 复制顶层字段到 actionSpec
            actionSpec.type = normalizeActionType(actionModel.type || actionModel.actionType || actionSpec.type || "")
            actionSpec.targetRef = actionModel.targetRef || actionSpec.targetRef || ""
            actionSpec.trigger = actionModel.trigger
            actionSpec.enabled = actionModel.enabled !== false
            actionSpec.__fromStructuredModel = true
            actionSpec.__modelId = actionModel.id || ""
            normalizeActionParams(actionSpec)
            actionMap[actionModel.trigger].push(actionSpec)
        }

        return actionMap
    }

    /// @brief 规范化 schema 动作类型到内部动作类型
    function normalizeActionType(type) {
        const typeMap = {
            "setValue": "writeTag",
            "navigate": "switchPage",
            "emitEvent": "emitEvent"
        }
        return typeMap[type] || type
    }

    /// @brief 规范化 schema 参数：targetRef → 内部字段
    function normalizeActionParams(spec) {
        if (spec.targetRef && !spec.tag && !spec.pageId && !spec.property) {
            const nt = normalizeActionType(spec.type)
            if (nt === "writeTag") {
                spec.tag = spec.targetRef
            } else if (nt === "switchPage") {
                spec.pageId = spec.targetRef
            }
        }
        return spec
    }

    function metadataActionSpec(componentMeta, signalName) {
        const actionMap = componentMeta && componentMeta.actions ? componentMeta.actions : null
        if (!actionMap || !actionMap[signalName]) {
            return null
        }

        const metadataAction = actionMap[signalName]
        if (typeof metadataAction === "string") {
            if (metadataAction === "page") {
                return { type: "switchPage" }
            }
            if (metadataAction === "command") {
                return { type: "setProperty" }
            }
            return { type: metadataAction }
        }

        if (typeof metadataAction === "object") {
            return metadataAction
        }

        return null
    }

    function executeAction(actionSpec, signalValue, sourceWidget) {
        if (!actionSpec || !actionSpec.type) {
            return
        }

        function normalizeBooleanActionValue(rawValue, fallbackValue) {
            if (rawValue === undefined) {
                return fallbackValue
            }
            if (typeof rawValue === "boolean") {
                return rawValue
            }
            if (typeof rawValue === "string") {
                const lowered = rawValue.toLowerCase()
                if (lowered === "false" || lowered === "0" || lowered === "off" || lowered === "hidden") {
                    return false
                }
                if (lowered === "true" || lowered === "1" || lowered === "on" || lowered === "visible") {
                    return true
                }
            }
            return Boolean(rawValue)
        }

        const normalizedType = normalizeActionType(actionSpec.type)

        // emitEvent — 当前无事件总线，输出结构化日志
        if (normalizedType === "emitEvent") {
            const payload = {
                eventType: actionSpec.eventType || "generic",
                target: actionSpec.targetRef || "",
                timestamp: new Date().toISOString(),
                signal: signalValue !== undefined ? String(signalValue) : null,
                source: sourceWidget ? sourceWidget.objectName : "",
                modelId: actionSpec.__modelId || ""
            }
            console.log("[ActionDispatcher] ", JSON.stringify(payload))
            return
        }

        if (normalizedType === "writeTag") {
            if (!actionSpec.tag || !tagServiceRef) {
                return
            }

            const value = actionSpec.useSignalValue ? signalValue : actionSpec.value
            tagServiceRef.updateTagValue(actionSpec.tag, value)
            if (actionSpec.__fromStructuredModel) {
                console.log("Structured action executed", actionSpec.type, actionSpec.tag, String(value))
            }
            return
        }

        if (normalizedType === "setProperty") {
            const targetId = actionSpec.targetId || (sourceWidget ? sourceWidget.objectName : "")
            const target = widgetById[targetId] || sourceWidget
            if (!target || !actionSpec.property || !(actionSpec.property in target)) {
                return
            }

            const value = actionSpec.useSignalValue ? signalValue : actionSpec.value
            try {
                target[actionSpec.property] = value
                if (actionSpec.__fromStructuredModel) {
                    console.log("Structured action executed", actionSpec.type, target.objectName, actionSpec.property, String(value))
                }
            } catch (error) {
                console.warn("Failed to execute setProperty action", actionSpec.property, error)
            }
            return
        }

        if (normalizedType === "toggleVisible") {
            const targetId = actionSpec.targetId || (sourceWidget ? sourceWidget.objectName : "")
            const target = widgetById[targetId] || sourceWidget
            if (!target || !("visible" in target)) {
                return
            }

            const nextVisible = normalizeBooleanActionValue(actionSpec.value, !target.visible)
            target.visible = nextVisible
            if (actionSpec.__fromStructuredModel) {
                console.log("Structured action executed", actionSpec.type, target.objectName, "visible", String(nextVisible))
            }
            return
        }

        if (normalizedType === "switchPage") {
            const pageId = actionSpec.pageId || actionSpec.targetRef || ""
            if (!pageId) {
                console.warn("[ActionDispatcher] switchPage: no target specified")
                return
            }
            actionSpec.pageId = pageId
            if (!selectPage(actionSpec.pageId)) {
                console.warn("[ActionDispatcher] switchPage rejected unknown page", actionSpec.pageId)
                return
            }
            if (actionSpec.__fromStructuredModel) {
                console.log("Structured action executed", actionSpec.type, actionSpec.pageId)
            }
        }
    }

    function registerActions(target, itemData, componentMeta) {
        const actionMap = actionMapFromModels(itemData)
        if (!target || !itemData || !actionMap) {
            return
        }

        for (let signalName in actionMap) {
            const signalRef = target[signalName]
            if (!signalRef || typeof signalRef.connect !== "function") {
                continue
            }

            const actionList = normalizeActionList(actionMap[signalName])
            if (actionList.length === 0) {
                continue
            }

            const preparedActions = []
            for (let actionIndex = 0; actionIndex < actionList.length; ++actionIndex) {
                const actionSpec = actionList[actionIndex]
                if (!actionSpec || typeof actionSpec !== "object"
                        || Array.isArray(actionSpec) || Number.isInteger(actionSpec.length)
                        || (actionSpec.enabled !== undefined && actionSpec.enabled !== true)) {
                    continue
                }

                // Never infer a control action from malformed/implicit input.
                // The explicit historical actionType alias also takes priority
                // over the component's metadata default, just as type does.
                const explicitType = normalizeActionType(actionSpec.type || actionSpec.actionType || "")
                if (["switchPage", "writeTag", "setProperty", "toggleVisible", "emitEvent"].indexOf(explicitType) < 0) {
                    continue
                }
                const metadataSpec = metadataActionSpec(componentMeta, signalName)
                preparedActions.push(Object.assign({}, metadataSpec || {}, actionSpec, {type: explicitType}))
            }

            if (preparedActions.length === 0) {
                continue
            }

            const executorActions = []
            for (let preparedIndex = 0; preparedIndex < preparedActions.length; ++preparedIndex) {
                const preparedAction = preparedActions[preparedIndex]
                const actionId = preparedAction.id
                                 || preparedAction.actionId
                                 || preparedAction.__modelId
                                 || ((itemData.id || "runtime-widget") + "." + signalName + "." + preparedIndex)
                preparedAction.id = actionId
                executorActions.push(preparedAction)
            }

            const executor = actionExecutorRef
            // Scoped registration returns only accepted ephemeral handles.
            // Never execute a persistent ID from an unaccepted registration.
            if (executor) {
                if (typeof executor.registerScopedActions !== "function"
                        || typeof executor.executeScopedAction !== "function")
                    continue
                const handles = executor.registerScopedActions(executorActions, target)
                if (!handles || handles.length === 0) continue
                signalRef.connect(function(signalValue) {
                    for (let i = 0; i < handles.length; ++i)
                        executor.executeScopedAction(handles[i], target, signalValue)
                })
            } else {
                signalRef.connect(function(signalValue) {
                    for (let i = 0; i < executorActions.length; ++i)
                        executeAction(executorActions[i], signalValue, target)
                })
            }
        }
    }

    // Runtime card-edge anchors are explicitly topology markers, NOT
    // the physical symbol's pipe/nozzle coordinates. All share stageHost's
    // design-space zoom/pan and use the actual visual widget dimensions.
    function topologyPortPoint(widget, port, host) {
        if (!widget || !widget.visible || !(widget.width > 0) || !(widget.height > 0)
                || !Number.isFinite(widget.x) || !Number.isFinite(widget.y)
                || !Number.isFinite(widget.rotation) || !Number.isFinite(widget.scale))
            return null
        let x, y, dx, dy
        if (port === "in" || port === "left") {
            x = 0; y = widget.height / 2; dx = -1; dy = 0
        } else if (port === "out" || port === "right") {
            x = widget.width; y = widget.height / 2; dx = 1; dy = 0
        } else if (port === "top") {
            x = widget.width / 2; y = 0; dx = 0; dy = -1
        } else if (port === "bottom") {
            x = widget.width / 2; y = widget.height; dx = 0; dy = 1
        } else return null
        const point = widget.mapToItem(host, x, y)
        const direction = widget.mapToItem(host, x + dx, y + dy)
        const vx = direction.x - point.x, vy = direction.y - point.y
        const length = Math.sqrt(vx * vx + vy * vy)
        if (!Number.isFinite(point.x) || !Number.isFinite(point.y)
                || !Number.isFinite(length) || !(length > 0))
            return null
        return {x: point.x, y: point.y, dx: vx / length, dy: vy / length}
    }

    function resolveProcessTopology() {
        const empty = {declaredCount: 0, rows: [], diagnostics: []}
        if (!currentPage) return empty
        const definitions = activeProjectModel && activeProjectModel.processTopology
            ? activeProjectModel.processTopology : []
        const pageMatches = []
        const pageId = currentPage.id ? String(currentPage.id) : ""
        for (let i = 0; i < definitions.length; ++i) {
            if (definitions[i].pageId === pageId) pageMatches.push(definitions[i])
        }
        if (pageMatches.length !== 1) {
            // Never infer edges directly from an unvalidated source page.
            // Preview/legacy views without canonical projection cannot
            // silently claim an empty topology if they declare connections.
            const items = currentPage.items || []
            let declared = 0
            for (let i = 0; i < items.length; ++i) {
                if (items[i].connections === undefined) continue
                const cs = items[i].connections
                declared += cs && typeof cs.length === "number" ? cs.length : 1
            }
            if (declared || pageMatches.length)
                return {declaredCount: declared, rows: [],
                    diagnostics: [{code: "CONNECTION_PROJECTION_UNAVAILABLE"}]}
            return empty
        }

        const page = pageMatches[0]
        const diagnostics = []
        for (let i = 0; i < (page.diagnostics || []).length; ++i)
            diagnostics.push(page.diagnostics[i])
        if (diagnostics.length)
            return {declaredCount: page.declaredCount, rows: [], diagnostics: diagnostics}
        const host = sceneViewport.runtimeStageHost
        const edgeRows = page.edges || []
        const rows = []
        if (!host || edgeRows.length !== page.declaredCount)
            return {declaredCount: page.declaredCount, rows: [],
                diagnostics: [{code: "CONNECTION_PROJECTION_UNAVAILABLE"}]}

        // Use the stable actual scene identity, not an unrendered model item
        // or a placeholder. The objectName is assigned only on actual creation.
        function renderedWidget(id) {
            let found = null
            for (let i = 0; i < runtimeWidgets.length; ++i) {
                const widget = runtimeWidgets[i]
                if (!widget || widget.objectName !== id) continue
                if (found) return null
                found = widget
            }
            return found && widgetById[id] === found ? found : null
        }
        for (let i = 0; i < edgeRows.length; ++i) {
            const edge = edgeRows[i]
            const from = renderedWidget(edge.fromId)
            const to = renderedWidget(edge.toId)
            const p1 = topologyPortPoint(from, edge.fromPort, host)
            const p2 = topologyPortPoint(to, edge.toPort, host)
            if (!p1 || !p2) {
                diagnostics.push({code: "CONNECTION_VISUAL_ENDPOINT_UNAVAILABLE",
                    connectionId: edge.id, ownerId: edge.fromId})
                continue
            }
            rows.push({id: edge.id, fromId: edge.fromId, toId: edge.toId,
                fromPort: edge.fromPort, toPort: edge.toPort, medium: edge.medium,
                p1: p1, p2: p2})
        }
        return {declaredCount: page.declaredCount,
            rows: diagnostics.length ? [] : rows, diagnostics: diagnostics}
    }

    function topologyDiagnosticText(code) {
        switch (code) {
        case "CONNECTIONS_NOT_ARRAY": return "连接列表格式错误"
        case "CONNECTION_ID_INVALID": return "连接标识无效"
        case "CONNECTION_ID_DUPLICATE": return "连接标识重复"
        case "CONNECTION_ENDPOINT_INVALID": return "连接端点不存在、不唯一或不在本画面"
        case "CONNECTION_KIND_UNSUPPORTED": return "连接类型不支持"
        case "CONNECTION_PORT_UNSUPPORTED": return "连接端口不支持"
        case "CONNECTION_MEDIUM_UNSUPPORTED": return "连接介质不支持"
        case "CONNECTION_PAGE_ID_INVALID": return "画面标识无效或重复"
        case "CONNECTION_VISUAL_ENDPOINT_UNAVAILABLE": return "连接端点图元未呈现或不可见"
        default: return "缺少有效的工程拓扑投影"
        }
    }

    Component {
        id: processTopologyComponent
        Canvas {
            id: topologyCanvas
            objectName: "runtimeProcessTopologyCanvas"
            anchors.fill: parent
            // Behind the actual cards, not an overlay over industrial values.
            z: -2147483648
            antialiasing: true
            readonly property var presentation: sceneRoot.processTopologyPresentation
            property int paintedEdgeCount: 0
            visible: presentation.rows.length > 0
            onPresentationChanged: {
                paintedEdgeCount = 0
                requestPaint()
            }
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onVisibleChanged: if (visible) requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const rows = presentation.rows
                let count = 0
                for (let i = 0; i < rows.length; ++i) {
                    const row = rows[i], a = row.p1, b = row.p2
                    const bend = Math.max(24, Math.min(160,
                        Math.hypot(b.x - a.x, b.y - a.y) * 0.45))
                    const color = row.medium === "air" ? sceneRoot.tokens.chartSeries2
                        : row.medium === "oil" ? sceneRoot.tokens.pageWarningAmber
                        : sceneRoot.tokens.chartSeries1
                    ctx.lineWidth = 3
                    ctx.strokeStyle = color
                    // Dashed line means configured topology, never flow/quality.
                    ctx.setLineDash([8, 5])
                    ctx.beginPath()
                    ctx.moveTo(a.x, a.y)
                    ctx.bezierCurveTo(a.x + a.dx * bend, a.y + a.dy * bend,
                        b.x + b.dx * bend, b.y + b.dy * bend, b.x, b.y)
                    ctx.stroke()
                    ctx.setLineDash([])
                    ctx.fillStyle = color
                    ctx.beginPath(); ctx.arc(a.x, a.y, 5, 0, Math.PI * 2); ctx.fill()
                    ctx.beginPath(); ctx.arc(b.x, b.y, 5, 0, Math.PI * 2); ctx.fill()
                    ++count
                }
                paintedEdgeCount = count
            }
        }
    }

    function rebuildScene() {
        clearScene()

        if (!currentPage || !currentPage.items) {
            return
        }

        for (let i = 0; i < currentPage.items.length; ++i) {
            createRuntimeWidget(currentPage.items[i])
        }
        // Array mutations do not notify QML bindings. Publish the completed
        // actual-scene list once, after every endpoint has been instantiated.
        runtimeWidgets = runtimeWidgets.slice()
        if (sceneViewport.runtimeStageHost && processTopologyDeclaredCount > 0)
            processTopologyLayer = processTopologyComponent.createObject(sceneViewport.runtimeStageHost)
        const errors = processTopologyPresentation.diagnostics
        if (errors.length)
            console.warn("RUNTIME_PROCESS_TOPOLOGY_REJECTED", currentPageId, JSON.stringify(errors))
    }

    // projectDocument's change signal can precede reevaluation of its derived
    // activeProjectModel. Rebuild from the NEW authority only; carrying a
    // selected page ID across projects can keep the old visual page alive.
    onActiveProjectModelChanged: {
        selectedPageId = ""
        updateCurrentPage()
    }
    Component.onCompleted: updateCurrentPage()

    Connections {
        target: sceneRoot.tagSignalSourceRef ? sceneRoot.tagSignalSourceRef : null
        ignoreUnknownSignals: true

        function onTagValueChanged(name, newValue) {
            const boundTargets = sceneRoot.bindingTargetsByTag[name] || []
            for (let i = 0; i < boundTargets.length; ++i) {
                const bindingTarget = boundTargets[i]
                if (bindingTarget && bindingTarget.target) {
                    sceneRoot.evaluateBoundTarget(bindingTarget)
                    sceneRoot.refreshBoundTagState(bindingTarget.target)
                }
            }

            for (let i = 0; i < sceneRoot.runtimeWidgets.length; ++i) {
                const widget = sceneRoot.runtimeWidgets[i]
                if (widget && ("tagName" in widget) && ("tagValue" in widget) && widget.tagName === name
                        && (sceneRoot.boundQualityTagsByWidget[widget.objectName] || []).length === 0) {
                    widget.tagValue = newValue
                    sceneRoot.refreshBoundTagState(widget)
                }
            }
        }

        function onTagRuntimeStateChanged(name) {
            sceneRoot.refreshStateForTag(name)
        }

        function onTagRemoved(name) {
            sceneRoot.refreshStateForTag(name)
        }

        // #1177 阶段②诚实合规：连接态变更时重跑每控件状态刷新，使断连(stale)/恢复
        // 能诚实反映到控件，不冻结在最后 Good（#3037 已让 stale→"陈旧"渲染）。
        function onSourceConnectivityChanged(connectivity) {
            sceneRoot.sourceConnectivity = connectivity
            for (let i = 0; i < sceneRoot.runtimeWidgets.length; ++i) {
                const widget = sceneRoot.runtimeWidgets[i]
                if (widget) {
                    sceneRoot.refreshBoundTagState(widget)
                }
            }
        }
    }

    Component {
        id: videoP0TemplateComponent
        Templates.HyIndustrialVideoP0Template {}
    }

    Component {
        id: overviewP0TemplateComponent
        Templates.HyIndustrialOverviewP0Template {}
    }

    Component {
        id: overviewTemplateComponent
        Templates.HyIndustrialOverviewTemplate {}
    }

    Component {
        id: processTemplateComponent
        Templates.HyIndustrialProcessTemplate {}
    }

    Component {
        id: detailTemplateComponent
        Templates.HyIndustrialDetailTemplate {}
    }

    Component {
        id: videoTemplateComponent
        Templates.HyIndustrialVideoTemplate {}
    }

    // Persistent human-readable evidence of topology scope. Geometry markers
    // are intentionally not physical nozzle positions or live flow status.
    Rectangle {
        id: topologyNotice
        objectName: "runtimeProcessTopologyNotice"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        z: 60
        width: Math.max(1, Math.min(490, sceneRoot.width - sidebar.width - 24))
        height: topologyNoticeText.implicitHeight + 16
        radius: 5
        color: sceneRoot.themeSurfaceDeep
        border.width: 1
        border.color: sceneRoot.processTopologyErrorCount ? sceneRoot.themeDanger : sceneRoot.themeLine
        visible: sceneRoot.processTopologyDeclaredCount > 0 || sceneRoot.processTopologyErrorCount > 0
        Text {
            id: topologyNoticeText
            objectName: "runtimeProcessTopologyNoticeText"
            anchors.fill: parent
            anchors.margins: 8
            wrapMode: Text.Wrap
            font.pixelSize: 13
            color: sceneRoot.processTopologyErrorCount ? sceneRoot.themeWarning : sceneRoot.themeText
            text: sceneRoot.processTopologyErrorCount
                ? "工艺拓扑未呈现（" + sceneRoot.processTopologyErrorCount + " 项） · "
                  + sceneRoot.topologyDiagnosticText(sceneRoot.processTopologyPresentation.diagnostics[0].code)
                : !sceneRoot.processTopologyLayer ? "工艺拓扑未呈现 · 绘制层不可用"
                : sceneRoot.processTopologyRenderedCount !== sceneRoot.processTopologyDeclaredCount
                  ? "配置拓扑待绘制 · 非现场实时状态"
                  : "配置拓扑 · " + sceneRoot.processTopologyDeclaredCount
                    + " 条（边界端口，非现场实时状态）\n介质：蓝=水，青=气，琥珀=油"
        }
    }

    // ── Sidebar + Scene layout ──
    Row {
        anchors.fill: parent

        RuntimeComponents.HySidebar {
            id: sidebar
            pages: sceneRoot.activeProjectModel && sceneRoot.activeProjectModel.pages
                   ? sceneRoot.activeProjectModel.pages : []
            currentPageId: sceneRoot.selectedPageId
            onPageSelected: function(pageId) {
                sceneRoot.selectPage(pageId)
            }
        }

        RuntimeComponents.HyRuntimeSceneViewport {
            id: sceneViewport
            width: parent.width - sidebar.width
            height: parent.height
            sceneRoot: sceneRoot
            viewportX: sceneRoot.viewportX
            viewportY: sceneRoot.viewportY
            designWidth: sceneRoot.designWidth
            designHeight: sceneRoot.designHeight
            stageScale: sceneRoot.stageScale
            hasCurrentPage: sceneRoot.hasCurrentPage
            pageColor: sceneRoot.pageColor
            themeSoftLine: sceneRoot.themeSoftLine
            showingValidationLayout: sceneRoot.showingValidationLayout
            validationTemplate: sceneRoot.currentValidationTemplate
            themeObject: sceneRoot
        }
    }
}