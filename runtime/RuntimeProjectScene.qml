pragma ComponentBehavior: Bound

import QtQuick
import "templates" as Templates

Item {
    id: sceneRoot

    property var projectDocument: ({})
    property bool validationMode: false
    property var currentPage: null
    property string currentPageTitle: currentPage && currentPage.title ? currentPage.title : ""
    property int widgetCount: currentPage && currentPage.items ? currentPage.items.length : 0
    readonly property bool hasProjectPages: !!(projectDocument && projectDocument.pages && projectDocument.pages.length > 0)
    readonly property bool hasCurrentPage: !!currentPage
    readonly property bool showingValidationLayout: validationMode && currentPage && (!currentPage.items || currentPage.items.length === 0)
    property real userZoom: 1.0
    property real panX: 0
    property real panY: 0
    readonly property var tagServiceRef: (typeof tagManager !== "undefined" && tagManager)
                                         ? sceneRoot.tagManager
                                         : ({
                                              hasTag: function() { return false },
                                              getTagValue: function() { return 0 },
                                              updateTagValue: function() {}
                                          })
    readonly property var widgetCatalogRef: (typeof widgetFactory !== "undefined" && widgetFactory)
                                            ? sceneRoot.widgetFactory
                                            : ({
                                                 widgetMeta: function() { return null }
                                             })
    property color pageColor: {
        if (currentPage && currentPage.background && currentPage.background.color) {
            return currentPage.background.color
        }
        return "#0d1722"
    }
    readonly property color themeBase: "#07111a"
    readonly property color themeSurface: "#0d1d2b"
    readonly property color themeSurfaceAlt: "#102637"
    readonly property color themeSurfaceDeep: "#0b1722"
    readonly property color themeLine: "#214767"
    readonly property color themeSoftLine: "#17364d"
    readonly property color themeAccent: "#2dc6ff"
    readonly property color themeAccentSoft: "#153a54"
    readonly property color themeSuccess: "#4bd6a3"
    readonly property color themeWarning: "#ffb24d"
    readonly property color themeDanger: "#ff6f6f"
    readonly property color themeText: "#dbe8f2"
    readonly property color themeMuted: "#7e97ac"

    property real designWidth: 1280
    property real designHeight: 720

    readonly property real fitScale: Math.min(
        sceneRoot.width / Math.max(sceneRoot.designWidth, 1),
        sceneRoot.height / Math.max(sceneRoot.designHeight, 1)
    )
    readonly property real stageScale: fitScale * userZoom
    readonly property real viewportX: (sceneRoot.width - viewport.width) / 2 + panX
    readonly property real viewportY: (sceneRoot.height - viewport.height) / 2 + panY

    property var runtimeWidgets: []
    property var bindingTargetsByTag: ({})
    property var widgetById: ({})
    property string selectedPageId: ""

    function updateCurrentPage() {
        currentPage = null
        designWidth = 1280
        designHeight = 720

        if (!projectDocument || !projectDocument.pages || projectDocument.pages.length === 0) {
            clearScene()
            return
        }

        const requestedPageId = selectedPageId || projectDocument.entryPageId || ""
        currentPage = findPageById(requestedPageId)
        if (!currentPage) {
            currentPage = projectDocument.pages[0]
        }

        if (currentPage && currentPage.width > 0) {
            designWidth = currentPage.width
        } else if (projectDocument && projectDocument.designResolution && projectDocument.designResolution.width > 0) {
            designWidth = projectDocument.designResolution.width
        }

        if (currentPage && currentPage.height > 0) {
            designHeight = currentPage.height
        } else if (projectDocument && projectDocument.designResolution && projectDocument.designResolution.height > 0) {
            designHeight = projectDocument.designResolution.height
        }

        resetView()
        rebuildScene()
    }

    function findPageById(pageId) {
        if (!projectDocument || !projectDocument.pages || !pageId) {
            return null
        }

        for (let i = 0; i < projectDocument.pages.length; ++i) {
            const page = projectDocument.pages[i]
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

    function validationTemplateComponent(pageData) {
        const templateType = pageData && pageData.templateType ? pageData.templateType : ""
        const pageId = pageData && pageData.id ? pageData.id : ""

        if (templateType === "video-p0" || pageId === "video-p0-page") {
            return videoP0TemplateComponent
        }
        if (templateType === "overview-p0" || pageId === "overview-p0-page") {
            return overviewP0TemplateComponent
        }
        if (templateType === "overview" || pageId === "overview-page") {
            return overviewTemplateComponent
        }
        if (templateType === "video" || pageId === "video-page") {
            return videoTemplateComponent
        }
        if (templateType === "detail" || pageId === "detail-page") {
            return detailTemplateComponent
        }
        if (templateType === "process-p0" || templateType === "process" || pageId === "process-page") {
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

    function syncTagValue(target) {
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

        return rawValue
    }

    function applyBindingValue(target, propertyName, bindingSpec, rawValue) {
        if (!target || !(propertyName in target)) {
            return
        }

        let value = rawValue
        if ((value === undefined || value === null) && bindingSpec && bindingSpec.fallback !== undefined) {
            value = bindingSpec.fallback
        }

        try {
            target[propertyName] = convertBindingValue(value, bindingSpec ? bindingSpec.valueType : undefined)
        } catch (error) {
            console.warn("Failed to apply binding", propertyName, error)
        }
    }

    function registerBindings(target, itemData) {
        if (!target || !itemData || !itemData.bindings) {
            return
        }

        for (let propertyName in itemData.bindings) {
            if (!(propertyName in target)) {
                continue
            }

            const bindingSpec = normalizeBinding(itemData.bindings[propertyName])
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

            if (tagServiceRef && tagServiceRef.hasTag(bindingSpec.tag)) {
                applyBindingValue(target, propertyName, bindingSpec, tagServiceRef.getTagValue(bindingSpec.tag))
            } else if (bindingSpec.fallback !== undefined) {
                applyBindingValue(target, propertyName, bindingSpec, bindingSpec.fallback)
            }
        }
    }

    function createRuntimeWidget(itemData) {
        const meta = widgetCatalogRef.widgetMeta(itemData.type)
        if (!meta || !meta.moduleUri || !meta.qmlTypeName) {
            console.warn("No widget meta for type", itemData.type)
            return
        }

        const qmlSource =
            "import QtQuick\n" +
            "import " + meta.moduleUri + "\n" +
            meta.qmlTypeName + " {}"

        const widget = Qt.createQmlObject(qmlSource, stage, itemData.id || itemData.type)
        widget.objectName = itemData.id || ""
        widget.x = itemData.x || 0
        widget.y = itemData.y || 0
        widget.z = itemData.zIndex !== undefined ? itemData.zIndex : 0
        widget.visible = itemData.visible !== false
        widget.width = itemData.width || meta.defaultWidth || widget.width
        widget.height = itemData.height || meta.defaultHeight || widget.height
        applyPropertyMap(widget, itemData.properties || {})
        registerBindings(widget, itemData)
        registerActions(widget, itemData)
        syncTagValue(widget)
        if (itemData.id) {
            widgetById[itemData.id] = widget
        }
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

    function executeAction(actionSpec, signalValue, sourceWidget) {
        if (!actionSpec || !actionSpec.type) {
            return
        }

        if (actionSpec.type === "writeTag") {
            if (!actionSpec.tag || !tagServiceRef) {
                return
            }

            const value = actionSpec.useSignalValue ? signalValue : actionSpec.value
            tagServiceRef.updateTagValue(actionSpec.tag, value)
            return
        }

        if (actionSpec.type === "setProperty") {
            const targetId = actionSpec.targetId || (sourceWidget ? sourceWidget.objectName : "")
            const target = widgetById[targetId]
            if (!target || !actionSpec.property || !(actionSpec.property in target)) {
                return
            }

            const value = actionSpec.useSignalValue ? signalValue : actionSpec.value
            try {
                target[actionSpec.property] = value
            } catch (error) {
                console.warn("Failed to execute setProperty action", actionSpec.property, error)
            }
            return
        }

        if (actionSpec.type === "switchPage") {
            selectPage(actionSpec.pageId)
        }
    }

    function registerActions(target, itemData) {
        if (!target || !itemData || !itemData.actions) {
            return
        }

        for (let signalName in itemData.actions) {
            const signalRef = target[signalName]
            if (!signalRef || typeof signalRef.connect !== "function") {
                continue
            }

            const actionList = normalizeActionList(itemData.actions[signalName])
            if (actionList.length === 0) {
                continue
            }

            signalRef.connect(function(signalValue) {
                for (let i = 0; i < actionList.length; ++i) {
                    executeAction(actionList[i], signalValue, target)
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
        target: (typeof tagManager !== "undefined" && tagManager) ? sceneRoot.tagManager : null
        ignoreUnknownSignals: true

        function onTagValueChanged(name, newValue) {
            const boundTargets = sceneRoot.bindingTargetsByTag[name] || []
            for (let i = 0; i < boundTargets.length; ++i) {
                const bindingTarget = boundTargets[i]
                if (bindingTarget && bindingTarget.target) {
                    sceneRoot.applyBindingValue(
                        bindingTarget.target,
                        bindingTarget.propertyName,
                        bindingTarget.bindingSpec,
                        newValue
                    )
                }
            }

            for (let i = 0; i < sceneRoot.runtimeWidgets.length; ++i) {
                const widget = sceneRoot.runtimeWidgets[i]
                if (widget && ("tagName" in widget) && ("tagValue" in widget) && widget.tagName === name) {
                    widget.tagValue = newValue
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

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#060d14" }
            GradientStop { position: 0.65; color: "#08111a" }
            GradientStop { position: 1.0; color: "#061019" }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#040a10"
        opacity: 0.42
    }

    Rectangle {
        id: viewport
        x: sceneRoot.viewportX
        y: sceneRoot.viewportY
        width: Math.max(sceneRoot.designWidth * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 320 : 0)
        height: Math.max(sceneRoot.designHeight * sceneRoot.stageScale, sceneRoot.hasCurrentPage ? 200 : 0)
        color: "#0b141d"
        border.width: sceneRoot.hasCurrentPage ? 1 : 0
        border.color: "#1f4462"
        clip: true
        visible: sceneRoot.hasCurrentPage

        Item {
            id: stage
            width: sceneRoot.designWidth
            height: sceneRoot.designHeight
            scale: sceneRoot.stageScale
            transformOrigin: Item.TopLeft

            Rectangle {
                anchors.fill: parent
                color: sceneRoot.pageColor
            }

            Repeater {
                model: 16

                Rectangle {
                    required property int index
                    x: index * (stage.width / 16)
                    y: 0
                    width: 1
                    height: stage.height
                    color: sceneRoot.themeSoftLine
                    opacity: 0.28
                }
            }

            Repeater {
                model: 8

                Rectangle {
                    required property int index
                    x: 0
                    y: index * (stage.height / 8)
                    width: stage.width
                    height: 1
                    color: sceneRoot.themeSoftLine
                    opacity: 0.24
                }
            }

            Loader {
                id: validationTemplateLoader
                anchors.fill: parent
                active: sceneRoot.showingValidationLayout
                visible: sceneRoot.showingValidationLayout
                sourceComponent: active ? sceneRoot.validationTemplateComponent(sceneRoot.currentPage) : null

                onLoaded: {
                    if (item) {
                        item.theme = sceneRoot
                    }
                }
            }
        }
    }

    DragHandler {
        id: scenePanHandler
        target: null
        acceptedButtons: Qt.MiddleButton
        property real startPanX: 0
        property real startPanY: 0
        onActiveChanged: {
            if (active) {
                startPanX = sceneRoot.panX
                startPanY = sceneRoot.panY
            }
        }
        onTranslationChanged: {
            sceneRoot.panX = startPanX + translation.x
            sceneRoot.panY = startPanY + translation.y
        }
    }

    WheelHandler {
        target: null
        onWheel: function(event) {
            if (event.angleDelta.y > 0) {
                sceneRoot.zoomIn()
            } else if (event.angleDelta.y < 0) {
                sceneRoot.zoomOut()
            }
        }
    }
}
