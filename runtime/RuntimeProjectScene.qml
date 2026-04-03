import QtQuick

Item {
    id: sceneRoot

    property var projectDocument: ({})
    property var currentPage: null
    property string currentPageTitle: currentPage && currentPage.title ? currentPage.title : ""
    property int widgetCount: currentPage && currentPage.items ? currentPage.items.length : 0
    readonly property bool hasProjectPages: !!(projectDocument && projectDocument.pages && projectDocument.pages.length > 0)
    readonly property bool hasCurrentPage: !!currentPage
    property real userZoom: 1.0
    property real panX: 0
    property real panY: 0
    readonly property var tagManagerRef: (typeof tagManager !== "undefined" && tagManager)
                                         ? sceneRoot.tagManager
                                         : ({
                                              hasTag: function() { return false },
                                              getTagValue: function() { return 0 },
                                              updateTagValue: function() {}
                                          })
    readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory)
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

    readonly property real designWidth: {
        if (currentPage && currentPage.width > 0) {
            return currentPage.width
        }
        if (projectDocument && projectDocument.designResolution && projectDocument.designResolution.width > 0) {
            return projectDocument.designResolution.width
        }
        return 1280
    }

    readonly property real designHeight: {
        if (currentPage && currentPage.height > 0) {
            return currentPage.height
        }
        if (projectDocument && projectDocument.designResolution && projectDocument.designResolution.height > 0) {
            return projectDocument.designResolution.height
        }
        return 720
    }

    readonly property real fitScale: Math.min(
        width / Math.max(designWidth, 1),
        height / Math.max(designHeight, 1)
    )
    readonly property real stageScale: fitScale * userZoom
    readonly property real viewportX: (width - viewport.width) / 2 + panX
    readonly property real viewportY: (height - viewport.height) / 2 + panY

    property var createdWidgets: []
    property var bindingTargets: ({})
    property var widgetIndex: ({})
    property string selectedPageId: ""

    function updateCurrentPage() {
        currentPage = null

        if (!projectDocument || !projectDocument.pages || projectDocument.pages.length === 0) {
            clearScene()
            return
        }

        const requestedPageId = selectedPageId || projectDocument.entryPageId || ""
        currentPage = findPageById(requestedPageId)
        if (!currentPage) {
            currentPage = projectDocument.pages[0]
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
        for (let i = 0; i < createdWidgets.length; ++i) {
            const widget = createdWidgets[i]
            if (widget) {
                widget.destroy()
            }
        }
        createdWidgets = []
        bindingTargets = ({})
        widgetIndex = ({})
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
        if (!target || !target.tagName || !tagManagerRef || !("tagValue" in target)) {
            return
        }

        if (tagManagerRef.hasTag(target.tagName)) {
            target.tagValue = tagManagerRef.getTagValue(target.tagName)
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

            if (!bindingTargets[bindingSpec.tag]) {
                bindingTargets[bindingSpec.tag] = []
            }

            bindingTargets[bindingSpec.tag].push({
                target: target,
                propertyName: propertyName,
                bindingSpec: bindingSpec
            })

            if (tagManagerRef && tagManagerRef.hasTag(bindingSpec.tag)) {
                applyBindingValue(target, propertyName, bindingSpec, tagManagerRef.getTagValue(bindingSpec.tag))
            } else if (bindingSpec.fallback !== undefined) {
                applyBindingValue(target, propertyName, bindingSpec, bindingSpec.fallback)
            }
        }
    }

    function createRuntimeWidget(itemData) {
        const meta = widgetFactoryRef.widgetMeta(itemData.type)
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
            widgetIndex[itemData.id] = widget
        }
        createdWidgets.push(widget)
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
            if (!actionSpec.tag || !tagManagerRef) {
                return
            }

            const value = actionSpec.useSignalValue ? signalValue : actionSpec.value
            tagManagerRef.updateTagValue(actionSpec.tag, value)
            return
        }

        if (actionSpec.type === "setProperty") {
            const targetId = actionSpec.targetId || (sourceWidget ? sourceWidget.objectName : "")
            const target = widgetIndex[targetId]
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
        target: sceneRoot.tagManagerRef

        function onTagValueChanged(name, newValue) {
            const boundTargets = sceneRoot.bindingTargets[name] || []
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

            for (let i = 0; i < sceneRoot.createdWidgets.length; ++i) {
                const widget = sceneRoot.createdWidgets[i]
                if (widget && ("tagName" in widget) && ("tagValue" in widget) && widget.tagName === name) {
                    widget.tagValue = newValue
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#081119"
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
                model: 12

                Rectangle {
                    required property int index
                    x: index * (stage.width / 12)
                    y: 0
                    width: 1
                    height: stage.height
                    color: "#2c5574"
                    opacity: 0.35
                }
            }

            Repeater {
                model: 6

                Rectangle {
                    required property int index
                    x: 0
                    y: index * (stage.height / 6)
                    width: stage.width
                    height: 1
                    color: "#2c5574"
                    opacity: 0.35
                }
            }

            Rectangle {
                x: stage.width * 0.05
                y: stage.height * 0.08
                width: stage.width * 0.28
                height: stage.height * 0.18
                radius: 22
                color: "#173a58"
                border.width: 1
                border.color: "#5aa8ff"
                opacity: 0.78
            }

            Rectangle {
                x: stage.width * 0.42
                y: stage.height * 0.22
                width: stage.width * 0.18
                height: stage.height * 0.5
                radius: 18
                color: "#163149"
                border.width: 1
                border.color: "#4c85b3"
                opacity: 0.74
            }

            Rectangle {
                x: stage.width * 0.67
                y: stage.height * 0.12
                width: stage.width * 0.23
                height: stage.height * 0.26
                radius: 18
                color: "#1b4060"
                border.width: 1
                border.color: "#74c0ff"
                opacity: 0.82
            }

            Rectangle {
                x: stage.width * 0.66
                y: stage.height * 0.48
                width: stage.width * 0.24
                height: stage.height * 0.2
                radius: 18
                color: "#10283d"
                border.width: 1
                border.color: "#3c6f97"
                opacity: 0.82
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
