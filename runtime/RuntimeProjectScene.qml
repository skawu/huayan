pragma ComponentBehavior: Bound

import QtQuick
import "components" as Industrial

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

            Item {
                id: validationLayout
                visible: sceneRoot.showingValidationLayout
                anchors.fill: parent

                readonly property var headerStatuses: [
                    { title: "Mode", value: "Auto", tone: sceneRoot.themeAccent },
                    { title: "Status", value: "Stable", tone: sceneRoot.themeSuccess },
                    { title: "Alarms", value: "02", tone: sceneRoot.themeWarning }
                ]
                readonly property var metricCards: [
                    { x: 36, y: 134, w: 228, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: sceneRoot.themeAccent },
                    { x: 280, y: 134, w: 228, h: 126, title: "Storage", value: "86.4", unit: "%", tone: sceneRoot.themeSuccess },
                    { x: 524, y: 134, w: 228, h: 126, title: "Energy", value: "5.8", unit: "MW", tone: sceneRoot.themeWarning },
                    { x: 768, y: 134, w: 228, h: 126, title: "Dispatch", value: "04", unit: "lines", tone: sceneRoot.themeAccent }
                ]
                readonly property var summaryCards: [
                    { title: "Unit Cluster", value: "12 online", tone: sceneRoot.themeSuccess },
                    { title: "Safety Chain", value: "Ready", tone: sceneRoot.themeAccent },
                    { title: "Maintenance", value: "1 pending", tone: sceneRoot.themeWarning }
                ]
                readonly property var alarmEvents: [
                    { line: "18:26  Conveyor 03 speed deviation", tone: sceneRoot.themeWarning },
                    { line: "18:28  Storage level trend stable", tone: sceneRoot.themeAccent },
                    { line: "18:31  Utility line inspection pending", tone: sceneRoot.themeDanger },
                    { line: "18:33  Dispatch route confirmed", tone: sceneRoot.themeSuccess }
                ]
                readonly property var summaryStripItems: [
                    { title: "Operations Log", tone: sceneRoot.themeAccent, description: "Placeholder block for industrial list, report, or bottom strip content." },
                    { title: "Dispatch Notes", tone: sceneRoot.themeSuccess, description: "Placeholder block for industrial list, report, or bottom strip content." },
                    { title: "Alarm Summary", tone: sceneRoot.themeWarning, description: "Placeholder block for industrial list, report, or bottom strip content." },
                    { title: "Production Snapshot", tone: sceneRoot.themeAccent, description: "Placeholder block for industrial list, report, or bottom strip content." }
                ]

                Industrial.IndustrialPageHeader {
                    x: 32
                    y: 24
                    width: parent.width - 64
                    height: 86
                    title: "CENTRAL CONTROL OVERVIEW"
                    subtitle: "Conveying / storage / safety / utility overview"
                    statusItems: validationLayout.headerStatuses
                    panelColor: sceneRoot.themeSurfaceDeep
                    lineColor: sceneRoot.themeLine
                    accentColor: sceneRoot.themeAccent
                    textColor: sceneRoot.themeText
                    mutedTextColor: sceneRoot.themeMuted
                    statusPanelColor: sceneRoot.themeSurfaceAlt
                    statusLineColor: sceneRoot.themeSoftLine
                }

                Repeater {
                    model: validationLayout.metricCards

                    delegate: Industrial.IndustrialMetricCard {
                        required property var modelData
                        x: modelData.x
                        y: modelData.y
                        width: modelData.w
                        height: modelData.h
                        title: modelData.title
                        value: modelData.value
                        unit: modelData.unit
                        toneColor: modelData.tone
                        panelColor: sceneRoot.themeSurface
                        lineColor: sceneRoot.themeLine
                        textColor: sceneRoot.themeText
                        mutedTextColor: sceneRoot.themeMuted
                    }
                }

                Industrial.IndustrialRegionPanel {
                    x: 36
                    y: 286
                    width: 1388
                    height: 522
                    title: "Process Main Region"
                    subtitle: "Flow area / equipment zone / route placeholders"
                    panelColor: sceneRoot.themeSurfaceDeep
                    lineColor: sceneRoot.themeLine
                    accentColor: sceneRoot.themeAccentSoft
                    textColor: sceneRoot.themeText
                    mutedTextColor: sceneRoot.themeMuted

                    Rectangle {
                        width: parent.width
                        height: 420
                        radius: 18
                        color: "#0a1824"
                        border.width: 1
                        border.color: sceneRoot.themeSoftLine

                        Repeater {
                            model: 6

                            delegate: Rectangle {
                                id: equipmentCell
                                required property int index
                                x: 24 + index * 210
                                y: 54 + (index % 2) * 152
                                width: 172
                                height: 98
                                radius: 16
                                color: index % 2 === 0 ? "#0f2435" : "#112a3e"
                                border.width: 1
                                border.color: index % 3 === 0 ? sceneRoot.themeAccent : sceneRoot.themeSoftLine

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 6

                                    Text { text: equipmentCell.index < 3 ? "Conveyor Zone" : "Equipment Cell"; color: sceneRoot.themeMuted; font.pixelSize: 11 }
                                    Text { text: equipmentCell.index < 3 ? ("CV-0" + (equipmentCell.index + 1)) : ("EQ-1" + equipmentCell.index); color: sceneRoot.themeText; font.pixelSize: 20; font.bold: true }
                                    Text { text: equipmentCell.index % 2 === 0 ? "Running" : "Standby"; color: equipmentCell.index % 2 === 0 ? sceneRoot.themeSuccess : sceneRoot.themeWarning; font.pixelSize: 12; font.bold: true }
                                }
                            }
                        }

                        Rectangle {
                            x: 424
                            y: 128
                            width: 528
                            height: 170
                            radius: 18
                            color: "#0f2030"
                            border.width: 1
                            border.color: sceneRoot.themeAccent

                            Column {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 8

                                Text { text: "Flow / Process Area"; color: sceneRoot.themeText; font.pixelSize: 18; font.bold: true }
                                Text { text: "Reserved for process topology, equipment graphics, and route overlays."; color: sceneRoot.themeMuted; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 12 }
                                Rectangle { width: parent.width - 10; height: 3; radius: 2; color: sceneRoot.themeAccent; opacity: 0.7 }
                                Text { text: "Reusable region frame in PR-F"; color: sceneRoot.themeAccent; font.pixelSize: 11; font.bold: true }
                            }
                        }
                    }
                }

                Rectangle {
                    x: 1454
                    y: 134
                    width: 708
                    height: 674
                    radius: 22
                    color: sceneRoot.themeSurface
                    border.width: 1
                    border.color: sceneRoot.themeLine

                    Column {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 12

                        Text { text: "Status Summary"; color: sceneRoot.themeText; font.pixelSize: 20; font.bold: true }

                        Repeater {
                            model: validationLayout.summaryCards

                            delegate: Industrial.IndustrialStatusCard {
                                required property var modelData
                                width: parent.width
                                height: 92
                                title: modelData.title
                                value: modelData.value
                                toneColor: modelData.tone
                                panelColor: sceneRoot.themeSurfaceAlt
                                lineColor: sceneRoot.themeSoftLine
                                textColor: sceneRoot.themeText
                                mutedTextColor: sceneRoot.themeMuted
                            }
                        }

                        Industrial.IndustrialEventList {
                            width: parent.width
                            height: 240
                            title: "Alarm / Event List"
                            events: validationLayout.alarmEvents
                            panelColor: sceneRoot.themeSurfaceDeep
                            lineColor: sceneRoot.themeSoftLine
                            rowColor: "#0b1722"
                            textColor: sceneRoot.themeText
                        }
                    }
                }

                Industrial.IndustrialSummaryStrip {
                    x: 36
                    y: 838
                    width: 2126
                    height: 208
                    items: validationLayout.summaryStripItems
                    panelColor: sceneRoot.themeSurfaceDeep
                    lineColor: sceneRoot.themeLine
                    blockColor: sceneRoot.themeSurfaceAlt
                    blockLineColor: sceneRoot.themeSoftLine
                    textColor: sceneRoot.themeText
                    mutedTextColor: sceneRoot.themeMuted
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
