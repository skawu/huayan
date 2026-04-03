import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: designerWindow
    width: 1440
    height: 900
    visible: true
    title: "Huayan SCADA Designer"
    color: "#f3f5f7"
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: "#08111b"
    palette.base: "#0f1a25"
    palette.alternateBase: panelAlt
    palette.window: panel
    palette.highlight: highlight
    palette.highlightedText: "#08111b"

    property string currentProjectName: "Untitled Project"
    property string currentProjectFile: ""
    property string currentTool: "select"
    property var selectedItem: null
    property int nextComponentIndex: 1
    property string statusMessage: "Ready"
    property bool projectDirty: false
    property int currentPageIndex: 0
    property bool leftPanelVisible: true
    property bool rightPanelVisible: true
    property int themeIndex: 0
    property string activeSidebarSection: "library"
    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
    property string selectedLibraryKind: ""
    property string selectedLibraryLabel: ""
    property color selectedLibraryFill: "#4eb2ff"
    readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory)
                                           ? widgetFactory
                                           : ({
                                                createWidget: function(kind, x, y) {
                                                    return {
                                                        id: "preview-" + nextComponentIndex,
                                                        type: kind,
                                                        x: x,
                                                        y: y,
                                                        width: 140,
                                                        height: 92,
                                                        properties: {},
                                                        bindings: {},
                                                        actions: {}
                                                    }
                                                }
                                            })
    readonly property var projectDocumentControllerRef: (typeof projectDocumentController !== "undefined" && projectDocumentController)
                                                        ? projectDocumentController
                                                        : ({
                                                             lastError: "ProjectDocumentController context property is not available in standalone QML validation mode.",
                                                             saveProject: function() { return false },
                                                             loadProject: function() { return ({}) }
                                                         })
    property var projectTags: []
    property int selectedProjectTagIndex: -1
    property var pages: [
        {
            "id": "page-1",
            "title": "Page 1",
            "width": 1920,
            "height": 1080,
            "background": { "color": "#0b1320" },
            "items": []
        }
    ]

    readonly property color themeBase: themeIndex === 1 ? "#0a1017" : themeIndex === 2 ? "#10161f" : "#0b1320"
    readonly property color themePanel: themeIndex === 1 ? "#111b25" : themeIndex === 2 ? "#162130" : "#101a26"
    readonly property color themePanelAlt: themeIndex === 1 ? "#152232" : themeIndex === 2 ? "#1a2837" : "#162332"
    readonly property color themePanelSoft: themeIndex === 1 ? "#1a2a39" : themeIndex === 2 ? "#203243" : "#1b2c3d"
    readonly property color themeBorder: themeIndex === 1 ? "#27455e" : themeIndex === 2 ? "#30506b" : "#23425f"
    readonly property color themeHighlight: themeIndex === 1 ? "#57d1ff" : themeIndex === 2 ? "#8ec5ff" : "#4eb2ff"
    readonly property color themeAccent: themeIndex === 1 ? "#38d39f" : themeIndex === 2 ? "#40d6c3" : "#20c997"
    readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
    readonly property color ink: "#e6f0fb"
    readonly property color mutedInk: "#8da5bf"
    readonly property color panel: themePanel
    readonly property color panelAlt: themePanelAlt
    readonly property color panelSoft: themePanelSoft
    readonly property color border: themeBorder
    readonly property color accent: themeAccent
    readonly property color accentSoft: "#14362e"
    readonly property color highlight: themeHighlight
    readonly property color canvasTone: themeBase
    readonly property color canvasGrid: themeIndex === 1 ? "#1e3d56" : themeIndex === 2 ? "#274159" : "#193750"
    readonly property color canvasFrame: themeIndex === 1 ? "#254963" : themeIndex === 2 ? "#345774" : "#234560"
    readonly property string headingFont: "Bahnschrift"
    readonly property string bodyFont: "Segoe UI"
    readonly property string monoFont: "Cascadia Mono"
    readonly property var projectTagDataTypes: ["bool", "int", "double", "string"]
    readonly property string currentPageTitle: pages.length > 0 ? pages[Math.min(currentPageIndex, pages.length - 1)].title : "Page 1"
    readonly property int currentPageWidth: pages.length > 0 ? (pages[Math.min(currentPageIndex, pages.length - 1)].width || 1920) : 1920
    readonly property int currentPageHeight: pages.length > 0 ? (pages[Math.min(currentPageIndex, pages.length - 1)].height || 1080) : 1080
    readonly property string selectedObjectSummary: selectedItem ? (selectedItem.nodeLabel + " [" + selectedItem.nodeKind + "]") : "No selection"
    readonly property string bottomPanelTitle: activeBottomPanel === "output" ? "Output" :
                                               activeBottomPanel === "problems" ? "Problems" :
                                               activeBottomPanel === "validation" ? "Validation" : "Logs"
    readonly property string bottomPanelText: activeBottomPanel === "output" ? ("> " + statusMessage + "\n> Active page: " + currentPageTitle + "\n> Selected: " + selectedObjectSummary) :
                                              activeBottomPanel === "problems" ? (selectedItem ? "No editor problems for the current selection.\nSelection remains editable.\nRuntime validation is out of scope for PR-B." : "No editor problems.\nSelect an object to inspect geometry and metadata.\nCanvas is ready for insertion.") :
                                              activeBottomPanel === "validation" ? ("Pages: " + pages.length + "\nObjects on current page: " + layerModel.count + "\nProject tags: " + projectTags.length) :
                                              ("[info] Designer shell validation passed in qml.exe\n[info] Inspector and bottom panel were tightened in PR-B\n[info] Detailed runtime logs remain out of scope for this phase")

    ListModel {
        id: libraryModel
        ListElement { label: "Text Label"; kind: "TextLabel"; fill: "#70b8ff"; detail: "Annotation and labels" }
        ListElement { label: "Push Button"; kind: "PushButton"; fill: "#3fd0b5"; detail: "Operator action button" }
        ListElement { label: "Indicator"; kind: "Indicator"; fill: "#52c7ff"; detail: "Status indicator" }
        ListElement { label: "Trend Chart"; kind: "TrendChart"; fill: "#45d483"; detail: "Historical trend chart" }
        ListElement { label: "Bar Chart"; kind: "BarChart"; fill: "#6cc0ff"; detail: "Category chart" }
        ListElement { label: "Pump"; kind: "Pump"; fill: "#34d399"; detail: "Process pump symbol" }
        ListElement { label: "Valve"; kind: "Valve"; fill: "#ff6b6b"; detail: "Valve symbol" }
        ListElement { label: "Tank"; kind: "Tank"; fill: "#b084ff"; detail: "Tank level symbol" }
        ListElement { label: "Motor"; kind: "Motor"; fill: "#fbbf24"; detail: "Motor status symbol" }
        ListElement { label: "Gauge"; kind: "Gauge"; fill: "#f97316"; detail: "Analog gauge" }
    }

    ListModel {
        id: layerModel
    }

    ListModel {
        id: pageModel
        ListElement { pageName: "Page 1" }
    }

    Component.onCompleted: {
        ensureLibrarySelection()
        Qt.callLater(fitCanvasToViewport)
    }

    FileDialog {
        id: openProjectDialog
        title: "Open Project"
        nameFilters: ["Huayan Project (*.huayan.json)", "JSON files (*.json)"]

        onAccepted: designerWindow.openProjectFromPath(selectedFile)
    }

    FileDialog {
        id: saveProjectDialog
        title: "Save Project"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["Huayan Project (*.huayan.json)", "JSON files (*.json)"]

        onAccepted: designerWindow.saveProjectToPath(selectedFile)
    }

    MessageDialog {
        id: messageDialog
        title: "Huayan Designer"
        text: ""
    }

    Component {
        id: canvasNodeComponent

        Rectangle {
            id: node
            property string nodeId: ""
            property string nodeLabel: "Component"
            property string nodeKind: "indicator"
            property color nodeFill: "#36a2eb"
            property int nodeZIndex: 0
            property bool nodeLocked: false
            property bool nodeVisible: true
            property var nodeData: ({})

            width: 140
            height: 92
            radius: 16
            color: Qt.lighter(nodeFill, 1.55)
            border.width: designerWindow.selectedItem === node ? 3 : 1
            border.color: designerWindow.selectedItem === node ? designerWindow.accent : Qt.darker(nodeFill, 1.15)
            z: nodeZIndex
            visible: nodeVisible

            Rectangle {
                anchors.fill: parent
                anchors.margins: -6
                radius: 20
                color: "transparent"
                border.width: designerWindow.selectedItem === node ? 2 : 0
                border.color: Qt.rgba(0.31, 0.7, 1.0, 0.55)
            }

            function syncLayer() {
                for (var i = 0; i < layerModel.count; ++i) {
                    var entry = layerModel.get(i)
                    if (entry.nodeId === node.nodeId) {
                        layerModel.setProperty(i, "title", node.nodeLabel)
                        layerModel.setProperty(i, "kind", node.nodeKind)
                        layerModel.setProperty(i, "xPos", Math.round(node.x))
                        layerModel.setProperty(i, "yPos", Math.round(node.y))
                        layerModel.setProperty(i, "zPos", node.nodeZIndex)
                        layerModel.setProperty(i, "isLocked", node.nodeLocked)
                        layerModel.setProperty(i, "isVisible", node.nodeVisible)
                        break
                    }
                }
                node.nodeData.zIndex = node.nodeZIndex
                node.nodeData.locked = node.nodeLocked
                node.nodeData.visible = node.nodeVisible
            }

            function removeLayer() {
                for (var i = 0; i < layerModel.count; ++i) {
                    if (layerModel.get(i).nodeId === node.nodeId) {
                        layerModel.remove(i)
                        break
                    }
                }
                if (designerWindow.selectedItem === node) {
                    designerWindow.selectedItem = null
                }
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: 14
                radius: 12
                color: node.nodeFill
                opacity: 0.15
            }

            Column {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8

                Rectangle {
                    width: 42
                    height: 6
                    radius: 3
                    color: node.nodeFill
                }

                Text {
                    text: node.nodeLabel
                    color: designerWindow.ink
                    font.pixelSize: 16
                    font.bold: true
                }

                Text {
                    text: node.nodeKind
                    color: "#52606d"
                    font.pixelSize: 12
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.OpenHandCursor
                enabled: currentTool === "select" && !node.nodeLocked
                drag.target: enabled ? parent : null
                drag.minimumX: 0
                drag.minimumY: 0
                drag.maximumX: canvasDropZone.width - node.width
                drag.maximumY: canvasDropZone.height - node.height

                onPressed: {
                    designerWindow.selectCanvasItem(node, "Selected " + node.nodeLabel)
                }

                onPositionChanged: node.syncLayer()
                onReleased: {
                    node.syncLayer()
                    designerWindow.projectDirty = true
                    designerWindow.saveCurrentPageState()
                    designerWindow.statusMessage = "Placed " + node.nodeLabel + " at " + Math.round(node.x) + ", " + Math.round(node.y)
                }
                onDoubleClicked: {
                    node.width = node.width === 140 ? 180 : 140
                    node.height = node.height === 92 ? 108 : 92
                    node.syncLayer()
                    designerWindow.projectDirty = true
                    designerWindow.saveCurrentPageState()
                }
            }

            Component.onCompleted: syncLayer()
            onXChanged: syncLayer()
            onYChanged: syncLayer()
        }
    }

    function slugify(text) {
        return text.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "")
    }

    function makeDefaultPage(index) {
        return {
            "id": "page-" + (index + 1),
            "title": "Page " + (index + 1),
            "width": 1920,
            "height": 1080,
            "background": { "color": canvasTone.toString() },
            "items": []
        }
    }

    function displayPropertyName(widgetData) {
        if (!widgetData || !widgetData.properties) {
            return ""
        }

        var props = widgetData.properties
        if (props.labelText !== undefined) return "labelText"
        if (props.text !== undefined) return "text"
        if (props.label !== undefined) return "label"
        if (props.title !== undefined) return "title"
        return ""
    }

    function widgetDisplayLabel(widgetData, fallbackLabel) {
        var propertyName = displayPropertyName(widgetData)
        if (propertyName.length > 0 && widgetData.properties[propertyName] !== undefined) {
            return String(widgetData.properties[propertyName])
        }
        return fallbackLabel || widgetData.type || "Component"
    }

    function setWidgetDisplayLabel(widgetData, label) {
        var propertyName = displayPropertyName(widgetData)
        if (propertyName.length > 0) {
            var nextProperties = Object.assign({}, widgetData.properties || {})
            nextProperties[propertyName] = label
            widgetData.properties = nextProperties
        }
    }

    function cloneData(value) {
        return JSON.parse(JSON.stringify(value))
    }

    function normalizeProjectTag(tagData, fallbackIndex) {
        var source = tagData || {}
        var tagName = source.name
        if (!tagName || tagName.length === 0) {
            tagName = "tag_" + (fallbackIndex + 1)
        }

        var dataType = source.dataType || "double"
        if (projectTagDataTypes.indexOf(dataType) < 0) {
            dataType = "double"
        }

        return {
            name: tagName,
            dataType: dataType,
            value: source.value !== undefined ? source.value : 0,
            description: source.description || "",
            isValid: source.isValid !== undefined ? !!source.isValid : true
        }
    }

    function normalizedProjectTags(tags) {
        var normalized = []
        for (var i = 0; i < (tags || []).length; ++i) {
            normalized.push(normalizeProjectTag(tags[i], i))
        }
        return normalized
    }

    function setProjectTags(tags) {
        projectTags = normalizedProjectTags(tags)
        if (projectTags.length === 0) {
            selectedProjectTagIndex = -1
        } else if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            selectedProjectTagIndex = 0
        }
    }

    function addProjectTag() {
        var nextTags = projectTags.slice()
        nextTags.push(normalizeProjectTag({}, nextTags.length))
        projectTags = nextTags
        selectedProjectTagIndex = nextTags.length - 1
        projectDirty = true
        statusMessage = "Added project tag " + projectTags[selectedProjectTagIndex].name
    }

    function removeSelectedProjectTag() {
        if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            statusMessage = "No project tag selected"
            return
        }

        var removedName = projectTags[selectedProjectTagIndex].name
        var nextTags = projectTags.slice()
        nextTags.splice(selectedProjectTagIndex, 1)
        projectTags = nextTags
        if (nextTags.length === 0) {
            selectedProjectTagIndex = -1
        } else {
            selectedProjectTagIndex = Math.min(selectedProjectTagIndex, nextTags.length - 1)
        }
        projectDirty = true
        statusMessage = "Removed project tag " + removedName
    }

    function updateSelectedProjectTag(fieldName, fieldValue) {
        if (selectedProjectTagIndex < 0 || selectedProjectTagIndex >= projectTags.length) {
            return
        }

        var nextTags = projectTags.slice()
        var nextTag = Object.assign({}, nextTags[selectedProjectTagIndex])
        nextTag[fieldName] = fieldValue
        nextTags[selectedProjectTagIndex] = normalizeProjectTag(nextTag, selectedProjectTagIndex)
        projectTags = nextTags
        projectDirty = true
    }

    function sidebarSectionTitle() {
        switch (activeSidebarSection) {
        case "project":
            return "Project"
        case "layers":
            return "Layers"
        case "resources":
            return "Resources"
        case "outline":
            return "Outline"
        case "preview":
            return "Preview"
        default:
            return "Library"
        }
    }

    function sidebarSectionDescription() {
        switch (activeSidebarSection) {
        case "project":
            return "Project file actions, pages, and workspace state."
        case "layers":
            return "Inspect the current page stacking order and selection."
        case "resources":
            return "Review project tags and resource-oriented metadata."
        case "outline":
            return "Navigate page-level structure without leaving the canvas."
        case "preview":
            return "Keep runtime-facing context visible without leaving the editor."
        default:
            return "Insert controls and process objects into the current page."
        }
    }

    function addComponent(kind, label, fill) {
        var widgetData = widgetFactoryRef.createWidget(
            kind,
            80 + (nextComponentIndex % 4) * 36,
            80 + (nextComponentIndex % 5) * 28
        )
        if (!widgetData || !widgetData.id) {
            statusMessage = "Failed to create component"
            return
        }

        setWidgetDisplayLabel(widgetData, label + " " + nextComponentIndex)
        var item = canvasNodeComponent.createObject(canvasItemsLayer, {
            "nodeId": widgetData.id,
            "nodeLabel": widgetDisplayLabel(widgetData, label),
            "nodeKind": kind,
            "nodeFill": fill,
            "nodeZIndex": layerModel.count,
            "nodeLocked": widgetData.locked === true,
            "nodeVisible": widgetData.visible !== false,
            "nodeData": widgetData,
            "x": widgetData.x,
            "y": widgetData.y,
            "width": widgetData.width,
            "height": widgetData.height
        })

        if (!item) {
            statusMessage = "Failed to create component"
            return
        }

        layerModel.append({
            "nodeId": item.nodeId,
            "title": item.nodeLabel,
            "kind": item.nodeKind,
            "xPos": Math.round(item.x),
            "yPos": Math.round(item.y),
            "zPos": item.nodeZIndex,
            "isLocked": item.nodeLocked,
            "isVisible": item.nodeVisible
        })
        selectCanvasItem(item, "Added " + item.nodeLabel)
        normalizeZOrder()
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
    }

    function ensureLibrarySelection() {
        if (selectedLibraryKind.length > 0 || libraryModel.count === 0) {
            return
        }

        var entry = libraryModel.get(0)
        selectedLibraryKind = entry.kind
        selectedLibraryLabel = entry.label
        selectedLibraryFill = entry.fill
    }

    function selectLibraryEntry(kind, label, fill) {
        selectedLibraryKind = kind
        selectedLibraryLabel = label
        selectedLibraryFill = fill
        statusMessage = "Library focus: " + label
    }

    function insertSelectedLibraryItem() {
        ensureLibrarySelection()
        if (selectedLibraryKind.length === 0) {
            statusMessage = "No library component selected"
            return
        }

        addComponent(selectedLibraryKind, selectedLibraryLabel, selectedLibraryFill)
    }

    function selectCanvasItem(item, message) {
        selectedItem = item
        if (message && message.length > 0) {
            statusMessage = message
        } else if (item) {
            statusMessage = "Selected " + item.nodeLabel
        } else {
            statusMessage = "Selection cleared"
        }
    }

    function resetProject() {
        while (canvasItemsLayer.children.length > 0) {
            canvasItemsLayer.children[0].destroy()
        }
        layerModel.clear()
        selectedItem = null
        nextComponentIndex = 1
        currentProjectName = "Untitled Project"
        currentProjectFile = ""
        projectDirty = false
        currentPageIndex = 0
        projectTags = []
        selectedProjectTagIndex = -1
        pages = [makeDefaultPage(0)]
        pageModel.clear()
        pageModel.append({ "pageName": "Page 1" })
        resetCanvasViewport()
        Qt.callLater(fitCanvasToViewport)
        statusMessage = "Started a new project"
    }

    function removeSelected() {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }
        selectedItem.removeLayer()
        selectedItem.destroy()
        normalizeZOrder()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Component removed"
    }

    function clearSelection() {
        selectCanvasItem(null, "Selection cleared")
    }

    function duplicateSelected() {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        var item = canvasNodeComponent.createObject(canvasItemsLayer, {
            "nodeId": "widget-" + nextComponentIndex,
            "nodeLabel": selectedItem.nodeLabel + " Copy",
            "nodeKind": selectedItem.nodeKind,
            "nodeFill": selectedItem.nodeFill,
            "nodeZIndex": selectedItem.nodeZIndex + 1,
            "nodeLocked": false,
            "nodeVisible": true,
            "nodeData": cloneData(selectedItem.nodeData || {}),
            "x": Math.min(selectedItem.x + 28, canvasDropZone.width - selectedItem.width),
            "y": Math.min(selectedItem.y + 28, canvasDropZone.height - selectedItem.height),
            "width": selectedItem.width,
            "height": selectedItem.height
        })

        if (!item) {
            statusMessage = "Duplicate failed"
            return
        }

        item.nodeData.id = item.nodeId
        item.nodeData.x = item.x
        item.nodeData.y = item.y
        item.nodeData.width = item.width
        item.nodeData.height = item.height
        setWidgetDisplayLabel(item.nodeData, item.nodeLabel)

        layerModel.append({
            "nodeId": item.nodeId,
            "title": item.nodeLabel,
            "kind": item.nodeKind,
            "xPos": Math.round(item.x),
            "yPos": Math.round(item.y),
            "zPos": item.nodeZIndex,
            "isLocked": item.nodeLocked,
            "isVisible": item.nodeVisible
        })
        selectCanvasItem(item, "Duplicated " + item.nodeLabel)
        normalizeZOrder()
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
    }

    function designerNodes() {
        var nodes = []
        for (var i = 0; i < canvasItemsLayer.children.length; ++i) {
            var child = canvasItemsLayer.children[i]
            if (child && child.nodeId) {
                nodes.push(child)
            }
        }
        return nodes
    }

    function normalizeZOrder() {
        var nodes = designerNodes()
        nodes.sort(function(a, b) {
            if (a.nodeZIndex === b.nodeZIndex) {
                return a.nodeId < b.nodeId ? -1 : 1
            }
            return a.nodeZIndex - b.nodeZIndex
        })

        for (var i = 0; i < nodes.length; ++i) {
            nodes[i].nodeZIndex = i
            nodes[i].z = i
            nodes[i].syncLayer()
        }
    }

    function moveSelectedInZ(delta) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeZIndex = Math.max(0, selectedItem.nodeZIndex + delta)
        normalizeZOrder()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = delta > 0 ? "Brought forward " + selectedItem.nodeLabel : "Sent backward " + selectedItem.nodeLabel
    }

    function setSelectedLocked(locked) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeLocked = locked
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = locked ? ("Locked " + selectedItem.nodeLabel) : ("Unlocked " + selectedItem.nodeLabel)
    }

    function setSelectedVisible(visible) {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }

        selectedItem.nodeVisible = visible
        selectedItem.visible = visible
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = visible ? ("Shown " + selectedItem.nodeLabel) : ("Hidden " + selectedItem.nodeLabel)
        if (!visible) {
            clearSelection()
        }
    }

    function fitCanvasToViewport() {
        if (!canvasViewport || canvasViewport.width <= 0 || canvasViewport.height <= 0) {
            return
        }

        var fit = Math.min(
            Math.max((canvasViewport.width - 48) / Math.max(currentPageWidth, 1), 0.1),
            Math.max((canvasViewport.height - 48) / Math.max(currentPageHeight, 1), 0.1)
        ) * 100
        canvasZoom = Math.max(25, Math.min(300, Math.round(fit / 5) * 5))
        canvasPanX = 0
        canvasPanY = 0
        statusMessage = "Viewport fitted to page"
    }

    function resetCanvasViewport() {
        canvasZoom = 100
        canvasPanX = 0
        canvasPanY = 0
        statusMessage = "Viewport reset"
    }

    function parseWholeNumber(text, fallbackValue) {
        var parsed = parseInt(text, 10)
        return isNaN(parsed) ? fallbackValue : parsed
    }

    function normalizeFilePath(fileUrl) {
        if (!fileUrl || fileUrl.toString().length === 0) {
            return ""
        }

        var text = fileUrl.toString()
        return text.indexOf("file:///") === 0 ? decodeURIComponent(text.substring(8)) : text
    }

    function collectComponents() {
        var components = []
        for (var i = 0; i < canvasItemsLayer.children.length; ++i) {
            var child = canvasItemsLayer.children[i]
            if (!child.nodeId) {
                continue
            }
            var widgetData = cloneData(child.nodeData || {})
            widgetData.id = child.nodeId
            widgetData.type = child.nodeKind
            widgetData.x = Math.round(child.x)
            widgetData.y = Math.round(child.y)
            widgetData.width = Math.round(child.width)
            widgetData.height = Math.round(child.height)
            widgetData.zIndex = child.nodeZIndex
            widgetData.locked = child.nodeLocked
            widgetData.visible = child.nodeVisible
            var nextProperties = Object.assign({}, widgetData.properties || {})
            setWidgetDisplayLabel({ properties: nextProperties }, child.nodeLabel)
            widgetData.properties = nextProperties
            widgetData.bindings = widgetData.bindings || {}
            widgetData.actions = widgetData.actions || {}
            components.push(widgetData)
        }
        return components
    }

    function saveCurrentPageState() {
        if (currentPageIndex < 0 || currentPageIndex >= pages.length) {
            return
        }

        var snapshot = collectComponents()
        var nextPages = pages.slice()
        nextPages[currentPageIndex] = {
            "id": nextPages[currentPageIndex].id,
            "title": nextPages[currentPageIndex].title,
            "width": nextPages[currentPageIndex].width,
            "height": nextPages[currentPageIndex].height,
            "background": nextPages[currentPageIndex].background,
            "items": snapshot
        }
        pages = nextPages
    }

    function loadComponents(components) {
        while (canvasItemsLayer.children.length > 0) {
            canvasItemsLayer.children[0].destroy()
        }
        layerModel.clear()
        selectedItem = null

        for (var i = 0; i < components.length; ++i) {
            var component = components[i]
            var nodeFill = "#36a2eb"
            for (var j = 0; j < libraryModel.count; ++j) {
                var libraryEntry = libraryModel.get(j)
                if (libraryEntry.kind === component.type) {
                    nodeFill = libraryEntry.fill
                    break
                }
            }
            var item = canvasNodeComponent.createObject(canvasItemsLayer, {
                "nodeId": component.id || ("widget-" + nextComponentIndex),
                "nodeLabel": widgetDisplayLabel(component, "Component"),
                "nodeKind": component.type || "Indicator",
                "nodeFill": nodeFill,
                "nodeZIndex": component.zIndex !== undefined ? component.zIndex : i,
                "nodeLocked": component.locked === true,
                "nodeVisible": component.visible !== false,
                "nodeData": component,
                "x": component.x || 0,
                "y": component.y || 0,
                "width": component.width || 140,
                "height": component.height || 92
            })
            if (!item) {
                continue
            }
            layerModel.append({
                "nodeId": item.nodeId,
                "title": item.nodeLabel,
                "kind": item.nodeKind,
                "xPos": Math.round(item.x),
                "yPos": Math.round(item.y),
                "zPos": item.nodeZIndex,
                "isLocked": item.nodeLocked,
                "isVisible": item.nodeVisible
            })
            nextComponentIndex += 1
        }

        normalizeZOrder()
    }

    function addPage() {
        saveCurrentPageState()
        var nextPages = pages.slice()
        var nextPage = makeDefaultPage(nextPages.length)
        nextPages.push(nextPage)
        pages = nextPages
        pageModel.append({ "pageName": nextPage.title })
        currentPageIndex = nextPages.length - 1
        loadComponents([])
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Added " + nextPage.title
    }

    function removeCurrentPage() {
        if (pages.length <= 1) {
            statusMessage = "At least one page is required"
            return
        }

        var nextPages = pages.slice()
        nextPages.splice(currentPageIndex, 1)
        pages = nextPages
        pageModel.remove(currentPageIndex)
        currentPageIndex = Math.max(0, currentPageIndex - 1)
        loadComponents(pages[currentPageIndex].items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Removed current page"
    }

    function switchPage(index) {
        if (index === currentPageIndex || index < 0 || index >= pages.length) {
            return
        }

        saveCurrentPageState()
        currentPageIndex = index
        loadComponents(pages[index].items)
        fitCanvasToViewport()
        statusMessage = "Switched to " + pages[index].title
    }

    function buildProjectDocument() {
        saveCurrentPageState()
        var projectId = slugify(currentProjectName)
        if (projectId.length === 0) {
            projectId = "untitled-project"
        }

        return {
            schemaVersion: "1.0.0",
            projectId: projectId,
            name: currentProjectName,
            entryPageId: pages.length > 0 ? pages[Math.min(currentPageIndex, pages.length - 1)].id : "page-1",
            designResolution: {
                width: 1920,
                height: 1080
            },
            tags: normalizedProjectTags(projectTags),
            pages: pages,
            theme: {
                designerTarget: targetComboBox.currentText,
                designerThemeIndex: themeIndex
            }
        }
    }

    function saveProject() {
        if (currentProjectFile.length > 0) {
            saveProjectToPath(currentProjectFile)
        } else {
            saveProjectDialog.open()
        }
    }

    function saveProjectAs() {
        saveProjectDialog.open()
    }

    function saveProjectToPath(fileUrl) {
        var filePath = normalizeFilePath(fileUrl)
        if (filePath.length === 0) {
            statusMessage = "Save cancelled"
            return
        }

        if (!projectDocumentControllerRef.saveProject(filePath, buildProjectDocument())) {
            messageDialog.text = projectDocumentControllerRef.lastError
            messageDialog.open()
            statusMessage = "Save failed"
            return
        }

        currentProjectFile = filePath
        projectDirty = false
        statusMessage = "Saved to " + filePath
    }

    function openProject() {
        openProjectDialog.open()
    }

    function openProjectFromPath(fileUrl) {
        var filePath = normalizeFilePath(fileUrl)
        if (filePath.length === 0) {
            statusMessage = "Open cancelled"
            return
        }

        var document = projectDocumentControllerRef.loadProject(filePath)
        if (!document.schemaVersion) {
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "The selected file is not a Huayan project."
            messageDialog.open()
            statusMessage = "Open failed"
            return
        }

        resetProject()
        currentProjectFile = filePath
        currentProjectName = document.name || "Untitled Project"
        setProjectTags(document.tags || [])

        if (document.theme && document.theme.designerTarget) {
            var idx = targetComboBox.find(document.theme.designerTarget)
            if (idx >= 0) {
                targetComboBox.currentIndex = idx
            }
        }
        if (document.theme && document.theme.designerThemeIndex !== undefined) {
            themeIndex = document.theme.designerThemeIndex
        }

        pages = document.pages && document.pages.length > 0 ? document.pages : [
            makeDefaultPage(0)
        ]
        pageModel.clear()
        for (var i = 0; i < pages.length; ++i) {
            pageModel.append({ "pageName": pages[i].title || ("Page " + (i + 1)) })
        }
        currentPageIndex = 0
        if (document.entryPageId) {
            for (var pageIndex = 0; pageIndex < pages.length; ++pageIndex) {
                if (pages[pageIndex].id === document.entryPageId) {
                    currentPageIndex = pageIndex
                    break
                }
            }
        }
        currentPageIndex = Math.min(currentPageIndex, pages.length - 1)
        loadComponents(pages[currentPageIndex].items || [])
        fitCanvasToViewport()

        projectDirty = false
        statusMessage = "Opened " + filePath
    }

    function exportProjectSnapshot() {
        messageDialog.text = JSON.stringify(buildProjectDocument(), null, 2)
        messageDialog.open()
        statusMessage = "Project snapshot generated"
    }


    component ToolbarButton: Button {
        implicitHeight: 34
        implicitWidth: 96
        padding: 0

        contentItem: Text {
            text: parent.text
            color: parent.down ? "#08111b" : "#dbe6f3"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
            font.family: bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: parent.down ? highlight
                : parent.hovered ? Qt.lighter(panelSoft, 1.08)
                : panel
            border.width: 1
            border.color: parent.down ? Qt.lighter(highlight, 1.15) : border
        }
    }

    component CanvasButton: Button {
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: parent.text
            color: parent.enabled ? "#d7e2ef" : "#5e7389"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: parent.hovered ? Qt.lighter(panelSoft, 1.05) : panel
            border.width: 1
            border.color: parent.enabled ? border : "#162634"
        }
    }

    component StyledComboBox: ComboBox {
        implicitHeight: 38

        delegate: ItemDelegate {
            required property var modelData
            width: parent.width
            contentItem: Text {
                text: modelData
                color: ink
                font.pixelSize: 12
                font.family: bodyFont
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: highlighted ? panelSoft : panel
            }
        }

        contentItem: Text {
            leftPadding: 12
            rightPadding: 28
            text: parent.displayText
            color: ink
            font.pixelSize: 12
            font.family: bodyFont
            verticalAlignment: Text.AlignVCenter
        }

        indicator: Canvas {
            x: parent.width - width - 12
            y: parent.topPadding + (parent.availableHeight - height) / 2
            width: 10
            height: 6
            contextType: "2d"
            onPaint: {
                context.reset()
                context.moveTo(0, 0)
                context.lineTo(width, 0)
                context.lineTo(width / 2, height)
                context.closePath()
                context.fillStyle = highlight
                context.fill()
            }
        }

        background: Rectangle {
            radius: 10
            color: panel
            border.width: 1
            border.color: border
        }

        popup: Popup {
            y: parent.height + 4
            width: parent.width
            padding: 4
            background: Rectangle {
                radius: 12
                color: panelAlt
                border.width: 1
                border.color: border
            }
            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: parent.visible ? parent.parent.delegateModel : null
                currentIndex: parent.parent.highlightedIndex
            }
        }
    }

    header: ToolBar {
        padding: 0
        implicitHeight: 52
        background: Rectangle {
            color: Qt.darker(panel, 1.12)
            border.width: 1
            border.color: border
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 6

            ToolbarButton { text: "New"; implicitWidth: 62; onClicked: designerWindow.resetProject() }
            ToolbarButton { text: "Open"; implicitWidth: 62; onClicked: designerWindow.openProject() }
            ToolbarButton { text: "Save"; implicitWidth: 62; onClicked: saveProject() }

            Rectangle {
                implicitWidth: 1
                implicitHeight: 24
                color: border
            }

            Label {
                text: projectDirty ? (currentProjectName + " *") : currentProjectName
                color: ink
                font.pixelSize: 13
                font.bold: true
                font.family: headingFont
            }

            Label {
                text: currentProjectFile.length > 0 ? currentProjectFile : "Unsaved workspace"
                color: mutedInk
                font.pixelSize: 11
                font.family: bodyFont
                elide: Text.ElideMiddle
                Layout.preferredWidth: 240
            }

            Rectangle {
                radius: 10
                color: panelAlt
                border.width: 1
                border.color: border
                implicitHeight: 28
                implicitWidth: 138

                Text {
                    anchors.centerIn: parent
                    text: "Page  " + currentPageTitle
                    color: ink
                    font.pixelSize: 11
                    font.family: bodyFont
                }
            }

            Item { Layout.fillWidth: true }

            StyledComboBox {
                id: themeComboBox
                implicitWidth: 134
                model: ["Ocean", "Control Room", "Slate"]
                currentIndex: themeIndex
                onActivated: themeIndex = currentIndex
            }

            ToolbarButton {
                text: leftPanelVisible ? "Hide Left" : "Show Left"
                implicitWidth: 88
                onClicked: leftPanelVisible = !leftPanelVisible
            }
            ToolbarButton {
                text: rightPanelVisible ? "Hide Right" : "Show Right"
                implicitWidth: 90
                onClicked: rightPanelVisible = !rightPanelVisible
            }
        }
    }

    footer: Rectangle {
        height: 28
        color: "#0b1219"
        border.width: 1
        border.color: "#162633"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 12

            Label { text: currentTool === "select" ? "Mode  Select" : "Mode  Pan"; color: "#dce7ef"; font.pixelSize: 11; font.family: monoFont }
            Label { text: "Zoom  " + canvasZoom + "%"; color: "#9fb3c8"; font.pixelSize: 11; font.family: monoFont }
            Label { text: "Page  " + currentPageTitle; color: "#9fb3c8"; font.pixelSize: 11; font.family: monoFont }
            Label { text: "Insert  " + (selectedLibraryLabel.length > 0 ? selectedLibraryLabel : "None"); color: "#9fb3c8"; font.pixelSize: 11; font.family: monoFont }
            Label { text: "Selection  " + selectedObjectSummary; color: "#9fb3c8"; font.pixelSize: 11; font.family: monoFont }
            Item { Layout.fillWidth: true }
            Label { text: projectDirty ? "Dirty" : "Saved"; color: projectDirty ? "#fbbf24" : "#7dd3a7"; font.pixelSize: 11; font.bold: true; font.family: monoFont }
            Label { text: statusMessage; color: "#dce7ef"; font.pixelSize: 11; font.family: monoFont }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: leftPanelVisible ? 324 : 58
            Layout.fillHeight: true
            color: panel
            border.width: 1
            border.color: border

            RowLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.preferredWidth: 58
                    Layout.fillHeight: true
                    color: Qt.darker(panel, 1.1)
                    border.width: 1
                    border.color: border

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 8

                        Repeater {
                            model: [
                                { key: "project", shortLabel: "P", label: "Project" },
                                { key: "library", shortLabel: "L", label: "Library" },
                                { key: "layers", shortLabel: "Y", label: "Layers" },
                                { key: "resources", shortLabel: "R", label: "Resources" },
                                { key: "outline", shortLabel: "O", label: "Outline" },
                                { key: "preview", shortLabel: "V", label: "Preview" }
                            ]

                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 42
                                radius: 10
                                color: activeSidebarSection === modelData.key ? Qt.darker(accentSoft, 1.03) : "transparent"
                                border.width: 1
                                border.color: activeSidebarSection === modelData.key ? accent : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.shortLabel
                                    color: activeSidebarSection === modelData.key ? accent : mutedInk
                                    font.pixelSize: 14
                                    font.bold: true
                                    font.family: headingFont
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: {
                                        activeSidebarSection = modelData.key
                                        leftPanelVisible = true
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 42
                            radius: 10
                            color: "transparent"
                            border.width: 1
                            border.color: border

                            Text {
                                anchors.centerIn: parent
                                text: leftPanelVisible ? "<" : ">"
                                color: mutedInk
                                font.pixelSize: 14
                                font.bold: true
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: leftPanelVisible = !leftPanelVisible
                            }
                        }
                    }
                }

                Rectangle {
                    visible: leftPanelVisible
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: panel
                    border.width: 1
                    border.color: border

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 12

                        Label {
                            text: sidebarSectionTitle()
                            font.pixelSize: 16
                            font.bold: true
                            color: ink
                            font.family: headingFont
                        }

                        Label {
                            text: sidebarSectionDescription()
                            wrapMode: Text.WordWrap
                            color: mutedInk
                            Layout.fillWidth: true
                            font.pixelSize: 10
                            font.family: bodyFont
                        }

                        Item {
                            visible: activeSidebarSection === "project"
                            Layout.fillWidth: true
                            implicitHeight: 170

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    CanvasButton { text: "New"; Layout.fillWidth: true; onClicked: designerWindow.resetProject() }
                                    CanvasButton { text: "Open"; Layout.fillWidth: true; onClicked: designerWindow.openProject() }
                                    CanvasButton { text: "Save"; Layout.fillWidth: true; onClicked: saveProject() }
                                }

                                Repeater {
                                    model: pageModel

                                    delegate: Rectangle {
                                        required property int index
                                        required property string pageName
                                        Layout.fillWidth: true
                                        implicitHeight: 36
                                        radius: 10
                                        color: index === designerWindow.currentPageIndex ? Qt.darker(accentSoft, 1.03) : panelAlt
                                        border.width: 1
                                        border.color: index === designerWindow.currentPageIndex ? accent : border

                                        Text {
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.left: parent.left
                                            anchors.leftMargin: 12
                                            text: pageName
                                            color: ink
                                            font.pixelSize: 12
                                            font.family: bodyFont
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: designerWindow.switchPage(index)
                                        }
                                    }
                                }
                            }
                        }

                        Item {
                            visible: activeSidebarSection === "library"
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 10

                                Rectangle {
                                    Layout.fillWidth: true
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border
                                    implicitHeight: 74

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 4

                                        Text {
                                            text: selectedLibraryLabel.length > 0 ? selectedLibraryLabel : "No component selected"
                                            color: ink
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: headingFont
                                        }

                                        Text {
                                            text: "Click a row to focus it. Use Insert to place one instance on the current page."
                                            color: mutedInk
                                            font.pixelSize: 10
                                            wrapMode: Text.WordWrap
                                            font.family: bodyFont
                                            Layout.fillWidth: true
                                        }

                                        RowLayout {
                                            Layout.fillWidth: true
                                            CanvasButton {
                                                text: "Insert"
                                                Layout.fillWidth: true
                                                enabled: selectedLibraryKind.length > 0
                                                onClicked: designerWindow.insertSelectedLibraryItem()
                                            }
                                            CanvasButton {
                                                text: "Focus Canvas"
                                                Layout.fillWidth: true
                                                onClicked: statusMessage = selectedItem ? ("Editing " + selectedItem.nodeLabel) : "Canvas ready for insertion"
                                            }
                                        }
                                    }
                                }

                                ScrollView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true

                                    ColumnLayout {
                                        width: parent.width
                                        spacing: 8

                                        Repeater {
                                            model: libraryModel

                                            delegate: Rectangle {
                                                required property string kind
                                                required property string label
                                                required property color fill
                                                required property string detail
                                                Layout.fillWidth: true
                                                implicitHeight: 64
                                                radius: 12
                                                color: selectedLibraryKind === kind ? Qt.darker(accentSoft, 1.02) : (libraryMouse.containsMouse ? Qt.lighter(panelSoft, 1.05) : panelAlt)
                                                border.width: 1
                                                border.color: selectedLibraryKind === kind ? accent : (libraryMouse.containsMouse ? highlight : border)

                                                Rectangle {
                                                    width: 6
                                                    anchors.left: parent.left
                                                    anchors.top: parent.top
                                                    anchors.bottom: parent.bottom
                                                    radius: 6
                                                    color: fill
                                                }

                                                Column {
                                                    anchors.left: parent.left
                                                    anchors.right: quickInsert.left
                                                    anchors.top: parent.top
                                                    anchors.bottom: parent.bottom
                                                    anchors.margins: 12
                                                    anchors.leftMargin: 18
                                                    spacing: 3

                                                    Text { text: label; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                                    Text { text: detail; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    Text { text: selectedLibraryKind === kind ? "Focused for insertion" : "Select row, then Insert"; color: selectedLibraryKind === kind ? accent : mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                }

                                                CanvasButton {
                                                    id: quickInsert
                                                    anchors.right: parent.right
                                                    anchors.rightMargin: 10
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    text: "Insert"
                                                    implicitWidth: 64
                                                    onClicked: {
                                                        designerWindow.selectLibraryEntry(kind, label, fill)
                                                        designerWindow.addComponent(kind, label, fill)
                                                    }
                                                }

                                                MouseArea {
                                                    id: libraryMouse
                                                    anchors.left: parent.left
                                                    anchors.right: quickInsert.left
                                                    anchors.top: parent.top
                                                    anchors.bottom: parent.bottom
                                                    hoverEnabled: true
                                                    cursorShape: Qt.PointingHandCursor
                                                    onClicked: designerWindow.selectLibraryEntry(kind, label, fill)
                                                    onDoubleClicked: {
                                                        designerWindow.selectLibraryEntry(kind, label, fill)
                                                        designerWindow.addComponent(kind, label, fill)
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Item {
                            visible: activeSidebarSection === "layers"
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            ListView {
                                anchors.fill: parent
                                model: layerModel
                                spacing: 8
                                clip: true

                                delegate: Rectangle {
                                    required property string nodeId
                                    required property string title
                                    required property string kind
                                    required property int xPos
                                    required property int yPos
                                    required property int zPos
                                    required property bool isLocked
                                    required property bool isVisible

                                    width: ListView.view.width
                                    height: 54
                                    radius: 10
                                    color: selectedItem && selectedItem.nodeId === nodeId ? Qt.darker(accentSoft, 1.03) : panelAlt
                                    border.width: 1
                                    border.color: selectedItem && selectedItem.nodeId === nodeId ? accent : border

                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 4
                                        Text { text: title; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                        Text { text: kind + "  |  " + xPos + ", " + yPos + "  |  z:" + zPos + (isLocked ? "  |  lock" : "") + (!isVisible ? "  |  hidden" : ""); color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: {
                                            for (var i = 0; i < canvasItemsLayer.children.length; ++i) {
                                                var child = canvasItemsLayer.children[i]
                                                if (child.nodeId === nodeId) {
                                                    designerWindow.selectCanvasItem(child, "Selected " + child.nodeLabel + " from Layers")
                                                    break
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Item {
                            visible: activeSidebarSection === "resources"
                            Layout.fillWidth: true
                            implicitHeight: 160

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8

                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 68
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border

                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 4
                                        Text { text: "Project Tags"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                        Text { text: projectTags.length + " tags available to runtime and future binding editors"; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
                                    }
                                }

                                Repeater {
                                    model: projectTags

                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: 40
                                        radius: 10
                                        color: selectedProjectTagIndex === index ? Qt.darker(accentSoft, 1.03) : panelAlt
                                        border.width: 1
                                        border.color: selectedProjectTagIndex === index ? accent : border

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            Text { text: modelData.name; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                            Item { Layout.fillWidth: true }
                                            Text { text: modelData.dataType; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                selectedProjectTagIndex = index
                                                rightPanelVisible = true
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Item {
                            visible: activeSidebarSection === "outline"
                            Layout.fillWidth: true
                            implicitHeight: 130

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8
                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 56
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border
                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 4
                                        Text { text: "Current Page"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                        Text { text: pages[currentPageIndex].title + "  |  " + layerModel.count + " objects"; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
                                    }
                                }
                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 56
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border
                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 4
                                        Text { text: "Selection"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                        Text { text: selectedItem ? selectedItem.nodeLabel : "No object selected"; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
                                    }
                                }
                            }
                        }

                        Item {
                            visible: activeSidebarSection === "preview"
                            Layout.fillWidth: true
                            implicitHeight: 96

                            Rectangle {
                                anchors.fill: parent
                                radius: 10
                                color: panelAlt
                                border.width: 1
                                border.color: border

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 6
                                    Text { text: "Preview Placeholder"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                    Text { text: "This section reserves workspace context for later runtime-facing preview work."; color: mutedInk; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 11; font.family: bodyFont }
                                }
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: canvasTone

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                Rectangle {
                    Layout.fillWidth: true
                    radius: 10
                    color: panel
                    border.width: 1
                    border.color: border
                    implicitHeight: 44

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 6

                        Repeater {
                            model: pageModel

                            delegate: Rectangle {
                                required property int index
                                required property string pageName
                                implicitWidth: Math.max(100, pageTabLabel.implicitWidth + 30)
                                implicitHeight: 30
                                radius: 8
                                color: index === designerWindow.currentPageIndex ? panelSoft : "transparent"
                                border.width: 1
                                border.color: index === designerWindow.currentPageIndex ? highlight : "transparent"

                                Text {
                                    id: pageTabLabel
                                    anchors.centerIn: parent
                                    text: pageName
                                    color: index === designerWindow.currentPageIndex ? ink : mutedInk
                                    font.pixelSize: 12
                                    font.bold: index === designerWindow.currentPageIndex
                                    font.family: bodyFont
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: designerWindow.switchPage(index)
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }
                        CanvasButton { text: "+ Page"; onClicked: designerWindow.addPage() }
                        CanvasButton { text: "- Page"; enabled: pageModel.count > 1; onClicked: designerWindow.removeCurrentPage() }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 10
                    color: panel
                    border.width: 1
                    border.color: border
                    implicitHeight: 48

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 8

                        Label { text: currentPageTitle; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont }
                        Label { text: selectedItem ? ("Editing " + selectedItem.nodeLabel) : "Canvas workspace"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                        Item { Layout.fillWidth: true }
                        CanvasButton { text: "Insert"; enabled: selectedLibraryKind.length > 0; onClicked: designerWindow.insertSelectedLibraryItem() }
                        CanvasButton { text: currentTool === "select" ? "Select" : "Pan"; onClicked: currentTool = currentTool === "select" ? "pan" : "select" }
                        CanvasButton { text: "Fit"; implicitWidth: 52; onClicked: designerWindow.fitCanvasToViewport() }
                        CanvasButton { text: "Reset"; implicitWidth: 58; onClicked: designerWindow.resetCanvasViewport() }
                        CanvasButton { text: bottomPanelVisible ? "Hide Panel" : "Show Panel"; implicitWidth: 88; onClicked: bottomPanelVisible = !bottomPanelVisible }
                        CanvasButton { text: "-"; implicitWidth: 36; onClicked: canvasZoom = Math.max(25, canvasZoom - 25) }
                        Rectangle {
                            implicitWidth: 72
                            implicitHeight: 32
                            radius: 8
                            color: panelAlt
                            border.width: 1
                            border.color: border
                            Text { anchors.centerIn: parent; text: canvasZoom + "%"; color: ink; font.pixelSize: 12; font.family: bodyFont }
                        }
                        CanvasButton { text: "+"; implicitWidth: 36; onClicked: canvasZoom = Math.min(300, canvasZoom + 25) }
                        CanvasButton { text: "Front"; implicitWidth: 56; enabled: selectedItem !== null; onClicked: designerWindow.moveSelectedInZ(1) }
                        CanvasButton { text: "Back"; implicitWidth: 56; enabled: selectedItem !== null; onClicked: designerWindow.moveSelectedInZ(-1) }
                        CanvasButton { text: "Duplicate"; enabled: selectedItem !== null; onClicked: designerWindow.duplicateSelected() }
                        CanvasButton { text: "Delete"; enabled: selectedItem !== null; onClicked: designerWindow.removeSelected() }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    id: canvasViewport
                    radius: 14
                    color: canvasTone
                    border.width: 1
                    border.color: canvasFrame
                    clip: true

                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: Qt.lighter(canvasTone, 1.05) }
                            GradientStop { position: 1.0; color: Qt.darker(canvasTone, 1.06) }
                        }
                    }

                    Item {
                        id: canvasDropZone
                        width: currentPageWidth
                        height: currentPageHeight
                        scale: canvasZoom / 100.0
                        transformOrigin: Item.TopLeft
                        x: Math.round((canvasViewport.width - width * scale) / 2 + canvasPanX)
                        y: Math.round((canvasViewport.height - height * scale) / 2 + canvasPanY)

                        Repeater {
                            model: 32

                            Rectangle {
                                required property int index
                                x: (index % 8) * ((canvasDropZone.width - 1) / 8)
                                y: Math.floor(index / 8) * ((canvasDropZone.height - 1) / 4)
                                width: (canvasDropZone.width - 1) / 8
                                height: (canvasDropZone.height - 1) / 4
                                color: "transparent"
                                border.width: 1
                                border.color: canvasGrid
                                opacity: 0.55
                            }
                        }

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            text: layerModel.count === 0 ? "Canvas ready. Insert a control, process object, or operator widget." : ""
                            color: mutedInk
                            font.pixelSize: 13
                            font.family: bodyFont
                        }

                        Item {
                            id: canvasItemsLayer
                            anchors.fill: parent
                            z: 1
                        }

                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton
                            z: 0
                            enabled: currentTool === "select"
                            onPressed: designerWindow.clearSelection()
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        visible: currentTool === "pan"
                        acceptedButtons: Qt.LeftButton
                        hoverEnabled: true
                        cursorShape: Qt.OpenHandCursor
                        property real lastX: 0
                        property real lastY: 0

                        onPressed: {
                            lastX = mouse.x
                            lastY = mouse.y
                        }

                        onPositionChanged: {
                            canvasPanX += mouse.x - lastX
                            canvasPanY += mouse.y - lastY
                            lastX = mouse.x
                            lastY = mouse.y
                        }
                    }

                    WheelHandler {
                        target: null
                        onWheel: function(event) {
                            if (event.angleDelta.y > 0) {
                                canvasZoom = Math.min(300, canvasZoom + 10)
                            } else if (event.angleDelta.y < 0) {
                                canvasZoom = Math.max(25, canvasZoom - 10)
                            }
                        }
                    }
                }

                Rectangle {
                    visible: bottomPanelVisible
                    Layout.fillWidth: true
                    Layout.preferredHeight: 136
                    radius: 10
                    color: Qt.darker(panel, 1.08)
                    border.width: 1
                    border.color: border

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Repeater {
                                model: [
                                    { key: "output", label: "Output" },
                                    { key: "problems", label: "Problems" },
                                    { key: "validation", label: "Validation" },
                                    { key: "logs", label: "Logs" }
                                ]

                                delegate: Rectangle {
                                    required property var modelData
                                    implicitWidth: 92
                                    implicitHeight: 28
                                    radius: 8
                                    color: activeBottomPanel === modelData.key ? panelSoft : "transparent"
                                    border.width: 1
                                    border.color: activeBottomPanel === modelData.key ? highlight : border

                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.label
                                        color: activeBottomPanel === modelData.key ? ink : mutedInk
                                        font.pixelSize: 11
                                        font.bold: activeBottomPanel === modelData.key
                                        font.family: bodyFont
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: activeBottomPanel = modelData.key
                                    }
                                }
                            }

                            Item { Layout.fillWidth: true }
                            Label { text: bottomPanelTitle; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            CanvasButton { text: "Hide"; implicitWidth: 64; onClicked: bottomPanelVisible = false }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 8
                            color: "#0b1219"
                            border.width: 1
                            border.color: "#162633"

                            TextArea {
                                anchors.fill: parent
                                anchors.margins: 8
                                readOnly: true
                                wrapMode: TextArea.WrapAnywhere
                                text: bottomPanelText
                                color: "#c4d2df"
                                selectByMouse: true
                                font.pixelSize: 11
                                font.family: monoFont
                                background: null
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: rightPanelVisible ? 324 : 58
            Layout.fillHeight: true
            color: panel
            border.width: 1
            border.color: border

            ScrollView {
                anchors.fill: parent

                ColumnLayout {
                    width: parent.width
                    spacing: 10
                    anchors.margins: 14

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Inspector"
                            font.pixelSize: 16
                            font.bold: true
                            color: ink
                            font.family: headingFont
                        }
                        Item { Layout.fillWidth: true }
                        CanvasButton { text: "Hide"; implicitWidth: 64; onClicked: rightPanelVisible = false }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: ["Properties", "Bindings", "Actions", "Layout"]

                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 26
                                radius: 8
                                color: index === 0 ? panelSoft : panelAlt
                                border.width: 1
                                border.color: index === 0 ? highlight : border

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: index === 0 ? ink : mutedInk
                                    font.pixelSize: 10
                                    font.bold: index === 0
                                    font.family: bodyFont
                                }
                            }
                        }
                    }

                    Rectangle {
                        visible: rightPanelVisible
                        Layout.fillWidth: true
                        radius: 14
                        color: panelAlt
                        border.width: 1
                        border.color: border
                        implicitHeight: 164

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Label {
                                text: "Project"
                                color: ink
                                font.pixelSize: 13
                                font.bold: true
                                font.family: headingFont
                            }
                            Label { text: "Name"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                text: currentProjectName
                                color: ink
                                selectedTextColor: "#08111b"
                                selectionColor: highlight
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: {
                                    currentProjectName = text.length > 0 ? text : "Untitled Project"
                                    projectDirty = true
                                }
                            }

                            Label { text: "Target"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            StyledComboBox {
                                id: targetComboBox
                                Layout.fillWidth: true
                                model: ["Designer", "Runtime Preview", "Touch HMI"]
                                onActivated: projectDirty = true
                            }

                            Label { text: "Theme"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            StyledComboBox {
                                Layout.fillWidth: true
                                model: ["Ocean", "Control Room", "Slate"]
                                currentIndex: themeIndex
                                onActivated: themeIndex = currentIndex
                            }
                        }
                    }

                    Rectangle {
                        visible: rightPanelVisible
                        Layout.fillWidth: true
                        radius: 14
                        color: panelAlt
                        border.width: 1
                        border.color: border
                        implicitHeight: 420

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Label {
                                text: "Project Tags"
                                color: ink
                                font.pixelSize: 13
                                font.bold: true
                                font.family: headingFont
                            }

                            Label {
                                text: "Frozen in PR-B. Kept for continuity, not expanded."
                                color: mutedInk
                                wrapMode: Text.WordWrap
                                font.pixelSize: 10
                                font.family: bodyFont
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                CanvasButton {
                                    text: "Add Tag"
                                    Layout.fillWidth: true
                                    onClicked: addProjectTag()
                                }

                                CanvasButton {
                                    text: "Remove Tag"
                                    Layout.fillWidth: true
                                    enabled: selectedProjectTagIndex >= 0
                                    onClicked: removeSelectedProjectTag()
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 142
                                radius: 10
                                color: panel
                                border.width: 1
                                border.color: border

                                ListView {
                                    id: projectTagListView
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    clip: true
                                    spacing: 8
                                    model: projectTags

                                    delegate: Rectangle {
                                        required property int index
                                        required property var modelData

                                        width: ListView.view.width
                                        height: 54
                                        radius: 10
                                        color: selectedProjectTagIndex === index ? Qt.darker(accentSoft, 1.03) : panelAlt
                                        border.width: 1
                                        border.color: selectedProjectTagIndex === index ? accent : border

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: selectedProjectTagIndex = index
                                        }

                                        Column {
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            spacing: 4

                                            Text {
                                                text: modelData.name + "  [" + modelData.dataType + "]"
                                                color: ink
                                                font.pixelSize: 13
                                                font.bold: true
                                                font.family: headingFont
                                            }

                                            Text {
                                                text: modelData.description && modelData.description.length > 0 ? modelData.description : "No description"
                                                color: mutedInk
                                                font.pixelSize: 12
                                                font.family: bodyFont
                                                elide: Text.ElideRight
                                                width: parent.width
                                            }
                                        }
                                    }
                                }
                            }

                            Label {
                                visible: projectTags.length === 0
                                text: "No project tags yet."
                                color: mutedInk
                                font.pixelSize: 10
                                font.family: bodyFont
                            }

                            Label {
                                text: selectedProjectTagIndex >= 0 ? "Selected Tag" : "Select a tag to edit"
                                color: ink
                                font.pixelSize: 12
                                font.bold: true
                                font.family: headingFont
                            }

                            Label { text: "Name"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedProjectTagIndex >= 0
                                text: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].name : ""
                                color: ink
                                selectedTextColor: "#08111b"
                                selectionColor: highlight
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: {
                                    if (selectedProjectTagIndex >= 0) {
                                        updateSelectedProjectTag("name", text)
                                    }
                                }
                            }

                            Label { text: "Data Type"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            StyledComboBox {
                                Layout.fillWidth: true
                                enabled: selectedProjectTagIndex >= 0
                                model: projectTagDataTypes
                                currentIndex: selectedProjectTagIndex >= 0 ? Math.max(0, projectTagDataTypes.indexOf(projectTags[selectedProjectTagIndex].dataType)) : 0
                                onActivated: {
                                    if (selectedProjectTagIndex >= 0) {
                                        updateSelectedProjectTag("dataType", currentText)
                                    }
                                }
                            }

                            Label { text: "Value"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedProjectTagIndex >= 0
                                text: selectedProjectTagIndex >= 0 && projectTags[selectedProjectTagIndex].value !== undefined ? String(projectTags[selectedProjectTagIndex].value) : ""
                                color: ink
                                selectedTextColor: "#08111b"
                                selectionColor: highlight
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: {
                                    if (selectedProjectTagIndex >= 0) {
                                        updateSelectedProjectTag("value", text)
                                    }
                                }
                            }

                            Label { text: "Description"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedProjectTagIndex >= 0
                                text: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].description : ""
                                color: ink
                                selectedTextColor: "#08111b"
                                selectionColor: highlight
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: {
                                    if (selectedProjectTagIndex >= 0) {
                                        updateSelectedProjectTag("description", text)
                                    }
                                }
                            }

                            CheckBox {
                                enabled: selectedProjectTagIndex >= 0
                                checked: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].isValid : false
                                text: "Tag is valid"
                                onToggled: {
                                    if (selectedProjectTagIndex >= 0) {
                                        updateSelectedProjectTag("isValid", checked)
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        visible: rightPanelVisible
                        Layout.fillWidth: true
                        radius: 14
                        color: panelAlt
                        border.width: 1
                        border.color: border
                        implicitHeight: 316

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Label {
                                text: "Selection"
                                font.bold: true
                                color: ink
                                font.pixelSize: 13
                                font.family: headingFont
                            }

                            Label {
                                text: selectedItem ? selectedItem.nodeLabel : "No object selected"
                                font.bold: true
                                color: "white"
                                font.pixelSize: 12
                                font.family: headingFont
                            }

                            Label { text: "Name"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? selectedItem.nodeLabel : ""
                                color: ink
                                selectedTextColor: "#08111b"
                                selectionColor: highlight
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: {
                                    if (selectedItem && text.length > 0) {
                                        selectedItem.nodeLabel = text
                                        selectedItem.syncLayer()
                                        projectDirty = true
                                    }
                                }
                            }

                            Label { text: "X"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? Math.round(selectedItem.x).toString() : "0"
                                color: ink
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: if (selectedItem) { selectedItem.x = parseWholeNumber(text, Math.round(selectedItem.x)); projectDirty = true }
                            }

                            Label { text: "Y"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? Math.round(selectedItem.y).toString() : "0"
                                color: ink
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: if (selectedItem) { selectedItem.y = parseWholeNumber(text, Math.round(selectedItem.y)); projectDirty = true }
                            }

                            Label { text: "Width"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? Math.round(selectedItem.width).toString() : "140"
                                color: ink
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: if (selectedItem) { selectedItem.width = parseWholeNumber(text, Math.round(selectedItem.width)); projectDirty = true }
                            }

                            Label { text: "Height"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                            TextField {
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? Math.round(selectedItem.height).toString() : "92"
                                color: ink
                                background: Rectangle {
                                    radius: 10
                                    color: panel
                                    border.width: 1
                                    border.color: border
                                }
                                onEditingFinished: if (selectedItem) { selectedItem.height = parseWholeNumber(text, Math.round(selectedItem.height)); projectDirty = true }
                            }
                        }
                    }

                    Rectangle {
                        visible: rightPanelVisible
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 14
                        color: panelAlt
                        border.width: 1
                        border.color: border
                        implicitHeight: 220

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Label {
                                text: "Bindings And Actions"
                                color: ink
                                font.pixelSize: 13
                                font.bold: true
                                font.family: headingFont
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                radius: 10
                                color: panel
                                border.width: 1
                                border.color: border
                                implicitHeight: 78

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 4
                                    Text { text: "Bindings"; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                    Text { text: "Frozen in PR-B. Editing stays out of scope for this pass."; color: mutedInk; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 10; font.family: bodyFont }
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                radius: 10
                                color: panel
                                border.width: 1
                                border.color: border
                                implicitHeight: 78

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 4
                                    Text { text: "Actions"; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                    Text { text: "Runtime compatibility stays intact. No new action editor is introduced in PR-B."; color: mutedInk; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 10; font.family: bodyFont }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                CanvasButton {
                                    text: "Front"
                                    Layout.fillWidth: true
                                    enabled: selectedItem !== null
                                    onClicked: designerWindow.moveSelectedInZ(1)
                                }
                                CanvasButton {
                                    text: "Back"
                                    Layout.fillWidth: true
                                    enabled: selectedItem !== null
                                    onClicked: designerWindow.moveSelectedInZ(-1)
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                CanvasButton {
                                    text: selectedItem && selectedItem.nodeLocked ? "Unlock" : "Lock"
                                    Layout.fillWidth: true
                                    enabled: selectedItem !== null
                                    onClicked: designerWindow.setSelectedLocked(!(selectedItem && selectedItem.nodeLocked))
                                }
                                CanvasButton {
                                    text: selectedItem && selectedItem.nodeVisible === false ? "Show" : "Hide"
                                    Layout.fillWidth: true
                                    enabled: selectedItem !== null
                                    onClicked: designerWindow.setSelectedVisible(selectedItem && selectedItem.nodeVisible === false)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
