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
    readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : "#ff9f43" : "#ff8a3d"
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
    readonly property var projectTagDataTypes: ["bool", "int", "double", "string"]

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
            property var nodeData: ({})

            width: 140
            height: 92
            radius: 16
            color: Qt.lighter(nodeFill, 1.55)
            border.width: designerWindow.selectedItem === node ? 3 : 1
            border.color: designerWindow.selectedItem === node ? designerWindow.accent : Qt.darker(nodeFill, 1.15)
            z: designerWindow.selectedItem === node ? 2 : 1

            function syncLayer() {
                for (var i = 0; i < layerModel.count; ++i) {
                    var entry = layerModel.get(i)
                    if (entry.nodeId === node.nodeId) {
                        layerModel.setProperty(i, "title", node.nodeLabel)
                        layerModel.setProperty(i, "kind", node.nodeKind)
                        layerModel.setProperty(i, "xPos", Math.round(node.x))
                        layerModel.setProperty(i, "yPos", Math.round(node.y))
                        break
                    }
                }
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
                drag.target: parent
                drag.minimumX: 0
                drag.minimumY: 0
                drag.maximumX: canvasDropZone.width - node.width
                drag.maximumY: canvasDropZone.height - node.height

                onPressed: {
                    designerWindow.selectedItem = node
                    designerWindow.statusMessage = "Selected " + node.nodeLabel
                }

                onPositionChanged: node.syncLayer()
                onDoubleClicked: {
                    node.width = node.width === 140 ? 180 : 140
                    node.height = node.height === 92 ? 108 : 92
                    node.syncLayer()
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

    function addComponent(kind, label, fill) {
        var widgetData = widgetFactory.createWidget(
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
            "yPos": Math.round(item.y)
        })
        selectedItem = item
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Added " + item.nodeLabel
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
        statusMessage = "Started a new project"
    }

    function removeSelected() {
        if (!selectedItem) {
            statusMessage = "Nothing selected"
            return
        }
        selectedItem.removeLayer()
        selectedItem.destroy()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Component removed"
    }

    function clearSelection() {
        selectedItem = null
        statusMessage = "Selection cleared"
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
            "yPos": Math.round(item.y)
        })
        selectedItem = item
        nextComponentIndex += 1
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Duplicated " + item.nodeLabel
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
                "yPos": Math.round(item.y)
            })
            nextComponentIndex += 1
        }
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

        if (!projectDocumentController.saveProject(filePath, buildProjectDocument())) {
            messageDialog.text = projectDocumentController.lastError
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

        var document = projectDocumentController.loadProject(filePath)
        if (!document.schemaVersion) {
            messageDialog.text = projectDocumentController.lastError.length > 0 ? projectDocumentController.lastError : "The selected file is not a Huayan project."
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
        implicitHeight: 106
        background: Rectangle {
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.darker(panel, 1.08) }
                GradientStop { position: 1.0; color: panel }
            }
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: border
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.topMargin: 10
            anchors.bottomMargin: 10
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ToolbarButton { text: "File"; implicitWidth: 72; onClicked: designerWindow.openProject() }
                ToolbarButton { text: "Edit"; implicitWidth: 72; onClicked: statusMessage = selectedItem ? "Use duplicate or delete on the canvas toolbar" : "Select a component to edit" }
                ToolbarButton { text: "View"; implicitWidth: 72; onClicked: { leftPanelVisible = !leftPanelVisible; rightPanelVisible = !rightPanelVisible } }

                Item { Layout.fillWidth: true }

                Label {
                    text: themeIndex === 0 ? "Ocean" : themeIndex === 1 ? "Control Room" : "Slate"
                    color: mutedInk
                    font.pixelSize: 12
                    font.family: bodyFont
                }

                StyledComboBox {
                    id: themeComboBox
                    implicitWidth: 140
                    model: ["Ocean", "Control Room", "Slate"]
                    currentIndex: themeIndex
                    onActivated: themeIndex = currentIndex
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Rectangle {
                    implicitWidth: 38
                    implicitHeight: 38
                    radius: 11
                    color: Qt.darker(panelSoft, 1.05)
                    border.width: 1
                    border.color: border

                    Item {
                        anchors.centerIn: parent
                        width: 18
                        height: 18

                        Rectangle { x: 0; y: 7; width: 4; height: 10; radius: 2; color: themeHighlight }
                        Rectangle { x: 7; y: 3; width: 4; height: 14; radius: 2; color: themeAccent }
                        Rectangle { x: 14; y: 8; width: 4; height: 9; radius: 2; color: themeAlert }
                    }
                }

                Column {
                    spacing: 2

                    Label {
                        text: "Huayan SCADA Designer"
                        color: "#f8fbff"
                        font.pixelSize: 18
                        font.bold: true
                        font.family: headingFont
                    }

                    Label {
                        text: selectedItem ? ("Editing " + selectedItem.nodeLabel) : "Hybrid editor for HMI composition and industrial operation views"
                        color: mutedInk
                        font.pixelSize: 11
                        font.family: bodyFont
                    }
                }

                Rectangle {
                    Layout.leftMargin: 8
                    radius: 999
                    color: Qt.darker(panelSoft, 1.04)
                    border.color: border
                    border.width: 1
                    implicitHeight: 38
                    implicitWidth: 230

                    Text {
                        anchors.centerIn: parent
                        text: projectDirty ? (currentProjectName + " *") : currentProjectName
                        color: ink
                        font.pixelSize: 13
                        font.family: bodyFont
                    }
                }

                Item { Layout.fillWidth: true }

                ToolbarButton {
                    text: leftPanelVisible ? "Hide Library" : "Show Library"
                    implicitWidth: 112
                    onClicked: leftPanelVisible = !leftPanelVisible
                }
                ToolbarButton {
                    text: rightPanelVisible ? "Hide Inspector" : "Show Inspector"
                    implicitWidth: 120
                    onClicked: rightPanelVisible = !rightPanelVisible
                }
                ToolbarButton {
                    text: "Open"
                    onClicked: designerWindow.openProject()
                }
                ToolbarButton {
                    text: "Save"
                    onClicked: saveProject()
                }
                ToolbarButton {
                    text: "Run Preview"
                    implicitWidth: 118
                    onClicked: statusMessage = "Runtime preview will be wired after the designer flow is stable"
                }
            }
        }
    }

    footer: Rectangle {
        height: 34
        color: "#0f1720"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 18

            Label {
                text: currentProjectFile.length > 0 ? statusMessage + " | " + currentProjectFile : statusMessage
                color: "#dce7ef"
            }

            Item { Layout.fillWidth: true }

            Label {
                text: selectedItem ? ("Selected: " + selectedItem.nodeLabel) : "Selected: none"
                color: "#9fb3c8"
            }

            Label {
                text: "Canvas 1920 x 1080"
                color: "#9fb3c8"
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: leftPanelVisible ? 300 : 58
            Layout.fillHeight: true
            color: panel
            border.width: 1
            border.color: border

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: leftPanelVisible ? 16 : 8
                spacing: 12

                CanvasButton {
                    Layout.fillWidth: true
                    text: leftPanelVisible ? "Collapse" : "Library"
                    onClicked: leftPanelVisible = !leftPanelVisible
                }

                Rectangle {
                    visible: leftPanelVisible
                    Layout.fillWidth: true
                    radius: 16
                    color: panelAlt
                    border.width: 1
                    border.color: border
                    implicitHeight: 92

                    Column {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 6

                        Label {
                            text: "Object Library"
                            font.pixelSize: 17
                            font.bold: true
                            color: ink
                            font.family: headingFont
                        }

                        Label {
                            text: "Build HMI pages with process objects, controls, and operator widgets."
                            wrapMode: Text.WordWrap
                            color: mutedInk
                            width: parent.width
                            font.pixelSize: 12
                            font.family: bodyFont
                        }
                    }
                }

                Repeater {
                    model: libraryModel

                    delegate: Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: leftPanelVisible ? 78 : 54
                        radius: 16
                        color: cardMouse.containsMouse ? Qt.lighter(panelSoft, 1.06) : panelAlt
                        border.width: 1
                        border.color: cardMouse.containsMouse ? highlight : border

                        Rectangle {
                            width: 38
                            height: 38
                            radius: 12
                            anchors.left: parent.left
                            anchors.leftMargin: leftPanelVisible ? 16 : 8
                            anchors.verticalCenter: parent.verticalCenter
                            color: model.fill
                            opacity: 0.18
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: leftPanelVisible ? 28 : 20
                            anchors.verticalCenter: parent.verticalCenter
                            text: model.label.substring(0, 1)
                            color: model.fill
                            font.pixelSize: 18
                            font.bold: true
                            font.family: headingFont
                        }

                        Rectangle {
                            visible: leftPanelVisible
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            anchors.margins: 10
                            width: 4
                            radius: 4
                            color: model.fill
                        }

                        Column {
                            visible: leftPanelVisible
                            anchors.fill: parent
                            anchors.margins: 14
                            anchors.leftMargin: 58
                            spacing: 4

                            Text {
                                text: model.label
                                color: ink
                                font.pixelSize: 15
                                font.bold: true
                                font.family: headingFont
                            }

                            Text {
                                text: model.detail
                                color: mutedInk
                                font.pixelSize: 12
                                font.family: bodyFont
                            }
                        }

                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: designerWindow.addComponent(model.kind, model.label, model.fill)
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: canvasTone

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 14

                Rectangle {
                    Layout.fillWidth: true
                    radius: 16
                    color: panel
                    border.width: 1
                    border.color: border
                    implicitHeight: 92

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 14

                        Column {
                            spacing: 4

                            Label {
                                text: pages[currentPageIndex].title
                                color: ink
                                font.pixelSize: 26
                                font.bold: true
                                font.family: headingFont
                            }

                            Label {
                                text: selectedItem ? ("Selected object: " + selectedItem.nodeLabel) : "Canvas-first editing with optional side panels"
                                color: mutedInk
                                font.pixelSize: 12
                                font.family: bodyFont
                            }
                        }

                        Item { Layout.fillWidth: true }

                        CanvasButton {
                            text: "New Project"
                            onClicked: designerWindow.resetProject()
                        }
                        CanvasButton {
                            text: currentTool === "select" ? "Select" : "Pan"
                            onClicked: currentTool = currentTool === "select" ? "pan" : "select"
                        }
                        CanvasButton {
                            text: "Duplicate"
                            enabled: selectedItem !== null
                            onClicked: designerWindow.duplicateSelected()
                        }
                        CanvasButton {
                            text: "Delete"
                            enabled: selectedItem !== null
                            onClicked: designerWindow.removeSelected()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    radius: 14
                    color: panel
                    border.width: 1
                    border.color: border
                    implicitHeight: 60

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        Repeater {
                            model: pageModel

                            delegate: Rectangle {
                                required property int index
                                required property string pageName
                                implicitWidth: Math.max(92, pageLabel.implicitWidth + 30)
                                implicitHeight: 36
                                radius: 12
                                color: index === designerWindow.currentPageIndex ? highlight : panelAlt
                                border.width: 1
                                border.color: index === designerWindow.currentPageIndex ? Qt.lighter(highlight, 1.12) : border

                                Text {
                                    id: pageLabel
                                    anchors.centerIn: parent
                                    text: pageName
                                    color: index === designerWindow.currentPageIndex ? "#08111b" : ink
                                    font.pixelSize: 12
                                    font.bold: true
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

                        CanvasButton {
                            text: "+ Page"
                            onClicked: designerWindow.addPage()
                        }

                        CanvasButton {
                            text: "- Page"
                            enabled: pageModel.count > 1
                            onClicked: designerWindow.removeCurrentPage()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 22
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
                        anchors.fill: parent
                        anchors.margins: 24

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
                                opacity: 0.7
                            }
                        }

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            text: layerModel.count === 0 ? "Canvas ready. Place a control, process object, or operator widget." : ""
                            color: mutedInk
                            font.pixelSize: 14
                            font.family: bodyFont
                        }

                        Item {
                            id: canvasItemsLayer
                            anchors.fill: parent
                        }

                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton
                            z: -1
                            onPressed: {
                                if (!mouse.accepted) {
                                    designerWindow.clearSelection()
                                }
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
                    spacing: 14
                    anchors.margins: 16

                    CanvasButton {
                        Layout.fillWidth: true
                        text: rightPanelVisible ? "Collapse" : "Inspector"
                        onClicked: rightPanelVisible = !rightPanelVisible
                    }

                    Label {
                        visible: rightPanelVisible
                        text: "Inspector"
                        font.pixelSize: 18
                        font.bold: true
                        color: ink
                        font.family: headingFont
                    }

                    Rectangle {
                        visible: rightPanelVisible
                        Layout.fillWidth: true
                        radius: 14
                        color: panelAlt
                        border.width: 1
                        border.color: border
                        implicitHeight: 176

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 10

                            Label {
                                text: "Project"
                                color: ink
                                font.pixelSize: 14
                                font.bold: true
                                font.family: headingFont
                            }
                            Label { text: "Name"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Target"; color: mutedInk; font.family: bodyFont }
                            StyledComboBox {
                                id: targetComboBox
                                Layout.fillWidth: true
                                model: ["Designer", "Runtime Preview", "Touch HMI"]
                                onActivated: projectDirty = true
                            }

                            Label { text: "Theme"; color: mutedInk; font.family: bodyFont }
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
                            anchors.margins: 14
                            spacing: 10

                            Label {
                                text: "Project Tags"
                                color: ink
                                font.pixelSize: 14
                                font.bold: true
                                font.family: headingFont
                            }

                            Label {
                                text: "Manage the project-level tag manifest used by the static backend."
                                color: mutedInk
                                wrapMode: Text.WordWrap
                                font.pixelSize: 12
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
                                font.family: bodyFont
                            }

                            Label {
                                text: selectedProjectTagIndex >= 0 ? "Selected Tag" : "Select a tag to edit"
                                color: ink
                                font.pixelSize: 13
                                font.bold: true
                                font.family: headingFont
                            }

                            Label { text: "Name"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Data Type"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Value"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Description"; color: mutedInk; font.family: bodyFont }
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
                        implicitHeight: 334

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 10

                            Label {
                                text: "Selection"
                                font.bold: true
                                color: ink
                                font.family: headingFont
                            }

                            Label {
                                text: selectedItem ? selectedItem.nodeLabel : "No object selected"
                                font.bold: true
                                color: "white"
                                font.family: headingFont
                            }

                            Label { text: "Name"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "X"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Y"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Width"; color: mutedInk; font.family: bodyFont }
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

                            Label { text: "Height"; color: mutedInk; font.family: bodyFont }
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
                            anchors.margins: 14
                            spacing: 10

                            Label {
                                text: "Layers"
                                color: ink
                                font.pixelSize: 14
                                font.bold: true
                                font.family: headingFont
                            }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                model: layerModel
                                spacing: 8
                                clip: true

                                delegate: Rectangle {
                                    required property string nodeId
                                    required property string title
                                    required property string kind
                                    required property int xPos
                                    required property int yPos

                                    width: ListView.view.width
                                    height: 58
                                    radius: 12
                                    color: selectedItem && selectedItem.nodeId === nodeId ? Qt.darker(accentSoft, 1.03) : panel
                                    border.width: 1
                                    border.color: selectedItem && selectedItem.nodeId === nodeId ? accent : border

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: {
                                            for (var i = 0; i < canvasItemsLayer.children.length; ++i) {
                                                var child = canvasItemsLayer.children[i]
                                                if (child.nodeId === nodeId) {
                                                    designerWindow.selectedItem = child
                                                    designerWindow.statusMessage = "Selected " + child.nodeLabel
                                                    break
                                                }
                                            }
                                        }
                                    }

                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 4

                                        Text {
                                            text: title
                                            color: ink
                                            font.pixelSize: 14
                                            font.bold: true
                                            font.family: headingFont
                                        }

                                        Text {
                                            text: kind + "  |  " + xPos + ", " + yPos
                                            color: mutedInk
                                            font.pixelSize: 12
                                            font.family: bodyFont
                                        }
                                    }
                                }
                            }

                            Label {
                                visible: layerModel.count === 0
                                text: "No objects on this page yet."
                                color: mutedInk
                                font.family: bodyFont
                            }
                        }
                    }
                }
            }
        }
    }
}
