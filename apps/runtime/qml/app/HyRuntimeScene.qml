pragma ComponentBehavior: Bound

import QtQuick
import "../components" as RuntimeComponents
import "../../templates" as Templates
import "RuntimeTemplateResolver.js" as RuntimeTemplateResolver

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: sceneRoot
    objectName: "runtimeScene"

    property var projectDocument: ({})
    readonly property var activeProjectModel: projectDocument && projectDocument.project ? projectDocument.project : projectDocument
    property bool validationMode: false
    property var currentPage: null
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
    readonly property var bindingEngineRef: (typeof bindingEngine !== "undefined" && bindingEngine)
                                            ? bindingEngine
                                            : null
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
        sceneRoot.width / Math.max(sceneRoot.designWidth, 1),
        sceneRoot.height / Math.max(sceneRoot.designHeight, 1)
    )
    readonly property real stageScale: fitScale * userZoom
    readonly property real viewportWidth: Math.max(sceneRoot.designWidth * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 320 : 0)
    readonly property real viewportHeight: Math.max(sceneRoot.designHeight * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 200 : 0)
    readonly property real viewportX: (sceneRoot.width - sceneRoot.viewportWidth) / 2 + panX
    readonly property real viewportY: (sceneRoot.height - sceneRoot.viewportHeight) / 2 + panY
    readonly property string currentValidationTemplateKey: sceneRoot.validationTemplateKey(sceneRoot.currentPage)
    readonly property Component currentValidationTemplate: sceneRoot.validationTemplateComponentByKey(sceneRoot.currentValidationTemplateKey)

    property var runtimeWidgets: []
    property var bindingTargetsByTag: ({})
    property var widgetById: ({})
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

        for (let i = 0; i < activeProjectModel.pages.length; ++i) {
            const page = activeProjectModel.pages[i]
            if (page.id === pageId) {
                return page
            }
        }

        return null
    }

    function selectPage(pageId) {
        if (!pageId || !findPageById(pageId)) {
            console.warn("Unknown runtime page", pageId)
            return
        }

        selectedPageId = pageId
        updateCurrentPage()
    }

    function clearScene() {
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
        widgetById = ({})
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
        if (!propertyMap) {
            return
        }

        for (let key in propertyMap) {
            try {
                target[key] = propertyMap[key]
            } catch (error) {
                console.warn("Failed to apply widget property", key, error)
            }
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
        if (!target || !target.tagName) {
            return
        }
        if (!tagSignalSourceRef || typeof tagSignalSourceRef.getTagInfo !== "function") {
            return
        }
        const info = tagSignalSourceRef.getTagInfo(target.tagName)
        if (!info || Object.keys(info).length === 0) {
            if ("tagFreshness" in target) {
                target.tagFreshness = "never-observed"
            }
            return
        }
        if ("tagFreshness" in target) {
            target.tagFreshness = info.freshness || "never-observed"
        }
        if ("tagQuality" in target) {
            const sq = (info.sampleQuality || "").toString().toLowerCase()
            // unknown 不得冒充 Good：归入 Uncertain(2)，避免空/未知质量被读成实时 Good。
            target.tagQuality = (sq === "bad") ? 1
                              : (sq === "uncertain" || sq === "unknown") ? 2 : 0
        }
    }

    function syncTagValue(target) {
        applyTagState(target)
        if (!target || !target.tagName || !tagServiceRef || !("tagValue" in target)) {
            return
        }

        if (tagServiceRef.hasTag(target.tagName)) {
            target.tagValue = tagServiceRef.getTagValue(target.tagName)
        }
    }

    function normalizeBinding(bindingValue) {
        if (typeof bindingValue === "string") {
            return {
                kind: "tag",
                tag: bindingValue
            }
        }

        if (!bindingValue || typeof bindingValue !== "object") {
            return null
        }

        if (bindingValue.tag) {
            return {
                kind: "tag",
                tag: bindingValue.tag,
                fallback: bindingValue.fallback,
                valueType: bindingValue.valueType
            }
        }

        return null
    }

    function bindingMapFromModels(itemData) {
        const bindingModels = itemData && itemData.bindingModels ? itemData.bindingModels : []
        if (!bindingModels || bindingModels.length === 0) {
            return itemData && itemData.bindings ? itemData.bindings : null
        }

        const bindingMap = ({})
        for (let i = 0; i < bindingModels.length; ++i) {
            const bindingModel = bindingModels[i]
            if (!bindingModel || !bindingModel.targetProperty || bindingModel.enabled === false) {
                continue
            }

            bindingMap[bindingModel.targetProperty] = {
                tag: bindingModel.sourceRef || "",
                fallback: bindingModel.options ? bindingModel.options.fallback : undefined,
                valueType: bindingModel.options ? bindingModel.options.valueType : undefined,
                sourcePath: bindingModel.sourcePath || "value",
                transformExpression: bindingModel.transformExpression || "",
                fromStructuredModel: true,
                modelId: bindingModel.id || ""
            }
        }
        return bindingMap
    }

    function metadataBindingSpec(componentMeta, propertyName) {
        const bindableMap = componentMeta && componentMeta.bindableProperties ? componentMeta.bindableProperties : null
        if (!bindableMap || !bindableMap[propertyName]) {
            return null
        }

        const metadataValueType = String(bindableMap[propertyName])
        return {
            kind: "tag",
            valueType: metadataValueType === "tag" ? undefined : metadataValueType
        }
    }

    function convertBindingValue(rawValue, valueType) {
        if (valueType === "bool") {
            return Boolean(rawValue)
        }

        if (valueType === "number") {
            return Number(rawValue)
        }

        if (valueType === "string") {
            return String(rawValue)
        }

        if (valueType === "array") {
            return Array.isArray(rawValue) ? rawValue : []
        }

        if (valueType === "object") {
            return (rawValue && typeof rawValue === "object" && !Array.isArray(rawValue)) ? rawValue : ({})
        }

        return rawValue
    }

    function resolveRuntimeBindingValue(bindingSpec) {
        if (!bindingSpec || !bindingSpec.tag || !tagServiceRef || !tagServiceRef.hasTag(bindingSpec.tag)) {
            return undefined
        }

        if (tagSignalSourceRef && typeof tagSignalSourceRef.readTagValue === "function") {
            return tagSignalSourceRef.readTagValue(
                        bindingSpec.tag,
                        bindingSpec.sourcePath || "value",
                        bindingSpec.fallback)
        }

        return tagServiceRef.getTagValue(bindingSpec.tag)
    }

    function applyBindingValue(target, propertyName, bindingSpec, rawValue) {
        if (!target || !(propertyName in target)) {
            return
        }

        let value = rawValue
        if (bindingSpec && bindingSpec.transformExpression) {
            try {
                value = (new Function("value", "return (" + bindingSpec.transformExpression + ");"))(rawValue)
            } catch (e) {
                console.warn("transformExpression failed", bindingSpec.transformExpression, e)
            }
        }
        if ((value === undefined || value === null) && bindingSpec && bindingSpec.fallback !== undefined) {
            value = bindingSpec.fallback
        }

        try {
            target[propertyName] = convertBindingValue(value, bindingSpec ? bindingSpec.valueType : undefined)
            if (bindingSpec && bindingSpec.fromStructuredModel) {
                console.log("Structured binding executed", target.objectName, propertyName, String(target[propertyName]))
            }
        } catch (error) {
            console.warn("Failed to apply binding", propertyName, error)
        }
    }

    function registerBindings(target, itemData, componentMeta) {
        const bindingMap = bindingMapFromModels(itemData)
        if (!target || !itemData || !bindingMap) {
            return
        }

        for (let propertyName in bindingMap) {
            if (!(propertyName in target)) {
                continue
            }

            const metadataSpec = metadataBindingSpec(componentMeta, propertyName)
            if (componentMeta && componentMeta.bindableProperties && !metadataSpec) {
                continue
            }

            const rawBindingSpec = normalizeBinding(bindingMap[propertyName])
            if (!rawBindingSpec) {
                continue
            }

            const bindingSpec = ({
                kind: rawBindingSpec.kind,
                tag: rawBindingSpec.tag,
                fallback: rawBindingSpec.fallback,
                valueType: rawBindingSpec.valueType !== undefined ? rawBindingSpec.valueType : (metadataSpec ? metadataSpec.valueType : undefined),
                fromStructuredModel: !!bindingMap[propertyName].fromStructuredModel,
                modelId: bindingMap[propertyName].modelId || "",
                sourcePath: bindingMap[propertyName].sourcePath || "value",
                transformExpression: rawBindingSpec.transformExpression || ""
            })
            if (!bindingSpec || bindingSpec.kind !== "tag" || !bindingSpec.tag) {
                continue
            }

            if (!bindingTargetsByTag[bindingSpec.tag]) {
                bindingTargetsByTag[bindingSpec.tag] = []
            }

            bindingTargetsByTag[bindingSpec.tag].push({
                target: target,
                propertyName: propertyName,
                bindingSpec: bindingSpec
            })

            // ── 注册到 C++ BindingEngine（带 transform 的绑定由场景侧 JS 求值，跳过 C++ 引擎以免重复/竞态）──
            if (sceneRoot.bindingEngineRef && !bindingSpec.transformExpression) {
                const cppBinding = ({
                    "id": bindingSpec.modelId || (target.objectName + "." + propertyName),
                    "tagName": bindingSpec.tag,
                    "sourceRef": bindingSpec.tag,
                    "sourcePath": bindingSpec.sourcePath,
                    "property": propertyName,
                    "fallback": bindingSpec.fallback,
                    "valueType": bindingSpec.valueType || ""
                })
                sceneRoot.bindingEngineRef.registerBinding(cppBinding, target)
            }

            const runtimeValue = resolveRuntimeBindingValue(bindingSpec)
            if (runtimeValue !== undefined) {
                applyBindingValue(target, propertyName, bindingSpec, runtimeValue)
            } else if (bindingSpec.fallback !== undefined) {
                applyBindingValue(target, propertyName, bindingSpec, bindingSpec.fallback)
            }
        }
    }

    function createRuntimeWidget(itemData) {
        const catalog = widgetCatalogRef || null
        const componentMeta = catalog && catalog.componentMetadata ? catalog.componentMetadata(itemData.type) : ({})
        const meta = catalog && catalog.widgetMeta ? catalog.widgetMeta(itemData.type) : null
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
        if (itemData.id) {
            widgetById[itemData.id] = widget
        }
        registerActions(widget, itemData, componentMeta)
        registerBindings(widget, itemData, componentMeta)
        syncTagValue(widget)
        runtimeWidgets.push(widget)
    }

    function normalizeActionList(actionValue) {
        if (!actionValue) {
            return []
        }

        if (Array.isArray(actionValue)) {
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
            if (!actionModel || !actionModel.trigger || actionModel.enabled === false) {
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
            selectPage(actionSpec.pageId)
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
                if (!actionSpec || typeof actionSpec !== "object") {
                    continue
                }

                const metadataSpec = metadataActionSpec(componentMeta, signalName)
                if (metadataSpec) {
                    preparedActions.push(Object.assign({}, metadataSpec, actionSpec))
                } else {
                    preparedActions.push(actionSpec)
                }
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

            if (actionExecutorRef) {
                actionExecutorRef.registerActions(executorActions, target)
            }

            signalRef.connect(function(signalValue) {
                for (let i = 0; i < executorActions.length; ++i) {
                    const actionSpec = executorActions[i]
                    if (actionExecutorRef) {
                        actionExecutorRef.executeAction(actionSpec.id, signalValue)
                    } else {
                        executeAction(actionSpec, signalValue, target)
                    }
                }
            })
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
    }

    onProjectDocumentChanged: updateCurrentPage()
    Component.onCompleted: updateCurrentPage()

    Connections {
        target: sceneRoot.tagSignalSourceRef ? sceneRoot.tagSignalSourceRef : null
        ignoreUnknownSignals: true

        function onTagValueChanged(name, newValue) {
            const boundTargets = sceneRoot.bindingTargetsByTag[name] || []
            for (let i = 0; i < boundTargets.length; ++i) {
                const bindingTarget = boundTargets[i]
                if (bindingTarget && bindingTarget.target) {
                    const resolvedValue = sceneRoot.resolveRuntimeBindingValue(bindingTarget.bindingSpec)
                    sceneRoot.applyBindingValue(
                        bindingTarget.target,
                        bindingTarget.propertyName,
                        bindingTarget.bindingSpec,
                        resolvedValue !== undefined ? resolvedValue : newValue
                    )
                }
            }

            for (let i = 0; i < sceneRoot.runtimeWidgets.length; ++i) {
                const widget = sceneRoot.runtimeWidgets[i]
                if (widget && ("tagName" in widget) && ("tagValue" in widget) && widget.tagName === name) {
                    widget.tagValue = newValue
                    sceneRoot.applyTagState(widget)
                }
            }
        }

        // #1177 阶段②诚实合规：连接态变更时重跑每控件状态刷新，使断连(stale)/恢复
        // 能诚实反映到控件，不冻结在最后 Good（#3037 已让 stale→"陈旧"渲染）。
        function onSourceConnectivityChanged(connectivity) {
            sceneRoot.sourceConnectivity = connectivity
            for (let i = 0; i < sceneRoot.runtimeWidgets.length; ++i) {
                const widget = sceneRoot.runtimeWidgets[i]
                if (widget) {
                    sceneRoot.applyTagState(widget)
                }
            }
        }
    }

    Component {
        id: videoP0TemplateComponent
        Templates.IndustrialVideoP0Template {}
    }

    Component {
        id: overviewP0TemplateComponent
        Templates.IndustrialOverviewP0Template {}
    }

    Component {
        id: overviewTemplateComponent
        Templates.IndustrialOverviewTemplate {}
    }

    Component {
        id: processTemplateComponent
        Templates.IndustrialProcessTemplate {}
    }

    Component {
        id: detailTemplateComponent
        Templates.IndustrialDetailTemplate {}
    }

    Component {
        id: videoTemplateComponent
        Templates.IndustrialVideoTemplate {}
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

        RuntimeComponents.RuntimeSceneViewport {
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