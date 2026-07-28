pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window
import "../components" as DesignerComponents
import "../dialogs" as DesignerDialogs
import "../online" as OnlineComponents
import Huayan.Online 1.0
import "DesignerCatalogs.js" as Catalogs
import "DesignerMetadata.js" as Metadata
import "DesignerPresets.js" as Presets
import "DesignerProjectIO.js" as ProjectIO
import "DesignerLogic.js" as Logic


ApplicationWindow {
    id: designerWindow
    width: 1600
    height: 900
    visible: true
    color: themeBase
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: "#08111b"
    palette.base: "#0f1a25"
    palette.alternateBase: panelAlt
    palette.window: panel
    palette.highlight: highlight
    palette.highlightedText: "#08111b"

    // T6-1 第七刀：注入窗口实例与模块依赖到 DesignerLogic.js（须在属性求值前完成）
    property bool _designerLogicReady: (Logic.init(designerWindow, Metadata, Catalogs, Presets, ProjectIO, widgetFactory, MqttConnectionManager, designerAutomationRef), true)

    property string currentProjectName: "Untitled Project"
    property string currentProjectAuthor: ""
    property string currentProjectVersion: "0.1.0"
    property string currentProjectDescription: ""
    property string currentProjectCreated: ""
    property string currentProjectModified: ""
    property string currentProjectFile: ""
    property string currentTool: "select"
    property var selectedItem: null
    property int nextComponentIndex: 1
    property string statusMessage: "Ready"
    property bool projectDirty: false
    property int autoSaveIntervalMs: 300000  // 5 minutes default, configurable
    property bool autoSaveEnabled: true

    Timer {
        id: autoSaveTimer
        interval: designerWindow.autoSaveIntervalMs
        running: designerWindow.autoSaveEnabled && designerWindow.currentProjectFile.length > 0 && designerWindow.projectDirty
        repeat: true
        onTriggered: {
            if (designerWindow.currentProjectFile.length > 0 && designerWindow.projectDirty) {
                designerWindow.saveProjectToPath(designerWindow.currentProjectFile)
                console.log("Auto-saved project to", designerWindow.currentProjectFile)
            }
        }
    }

    property var _undoStack: []
    property var _redoStack: []
    readonly property bool canUndo: _undoStack.length > 0
    readonly property bool canRedo: _redoStack.length > 0

    property int currentPageIndex: 0
    property bool leftPanelVisible: true
    property bool rightPanelVisible: true
    property int themeIndex: 0
    property string activeSidebarSection: "project"
    property bool bottomPanelVisible: true
    property string designerState: "overview"

    /// @brief Offline/Online mode indicator.
    /// Reflects the MqttConnectionManager connection state:
    ///   - false if connectionState is 0 (Disconnected)
    ///   - true if connectionState is 2 (Connected)
    /// Auto-set by Connections on MqttConnectionManager below.
    /// See: docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
    ///      docs/01-product/business-architecture.md §7
    property bool modeOnline: false
    readonly property string modeStatusMessage: {
        if (modeOnline) {
            if (MqttConnectionManager.connectionState === 2)
                return "Online — connected to " + MqttConnectionManager.brokerUri
            return "Online — connecting..."
        }
        return "Offline — local design only"
    }
    readonly property color modeColor: {
        if (MqttConnectionManager.connectionState === 2)
            return "#00cc66"
        if (MqttConnectionManager.connectionState === 1)
            return "#fbbf24"
        return "#808080"
    }

    property string activeBottomPanel: "output"
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
    readonly property var canvasViewportRef: workspacePane ? workspacePane.canvasViewportItem : null
    readonly property var canvasDropZoneRef: workspacePane ? workspacePane.canvasDropZoneItem : null
    readonly property var canvasItemsLayerRef: workspacePane ? workspacePane.canvasItemsLayerItem : null
    property string selectedLibraryKind: ""
    property string selectedLibraryLabel: ""
    property string selectedLibraryCategory: ""
    property string selectedLibraryDetail: ""
    property string selectedLibrarySourceType: "widget"
    property string selectedLibraryAssetFile: ""
    property color selectedLibraryFill: "#4eb2ff"
    property string selectedTemplateKey: "video-p0"
    property int selectedAssetIndex: -1
    property var p0PresetConfigs: ({
        "P0PresetMainline": { label: "CV-01 Mainline", length: 250, routeTag: "DRV" },
        "P0PresetCrusher": { title: "CR-01 Crusher", note: "Primary reduction" },
        "P0PresetFeederTransfer": { title: "FG-01 Feeder", note: "Transfer to chute" },
        "P0PresetDualSilo": { leftLabel: "Silo A", rightLabel: "Silo B", routeAText: "Route A", routeBText: "Route B" },
        "P0PresetRouteAnnotation": { title: "Route Logic", note: "Route A active / Route B standby" }
    })
    property var p0OverviewPresetConfigs: ({
        "P0OverviewPresetHeader": { title: "P0 Central Control Overview", subtitle: "Dispatch / storage / field health / alarms" },
        "P0OverviewPresetKpiBand": { title: "KPI Band", note: "Production / storage / health / alerts" },
        "P0OverviewPresetAreaMatrix": { title: "Overview Main Region", note: "Conveying / storage / utilities" },
        "P0OverviewPresetAlertRail": { title: "Dispatch And Alarm Rail", note: "Area health / alarm rail" }
    })
    property var p0VideoPresetConfigs: ({
        "P0VideoPresetHeader": { title: "P0 Joint Video Command", subtitle: "Video wall / alarm verification / dispatch watch" },
        "P0VideoPresetWall": { title: "Joint Video Wall", note: "Six feeds / field and utility watch" },
        "P0VideoPresetRail": { title: "Operations Rail", note: "State / event / alarm verification" },
        "P0VideoPresetBand": { title: "Joint Monitor Band", note: "Shift notes / response / field coverage" }
    })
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
                                                             exportProject: function() { return false },
                                                             loadProject: function() { return ({}) },
                                                             componentMetadataCatalog: function() { return [] },
                                                             componentMetadataFor: function() { return ({}) }
                                                         })
    readonly property var deviceModelEditorRef: (typeof deviceModelEditor !== "undefined" && deviceModelEditor)
                                                ? deviceModelEditor
                                                : ({
                                                     hasDevice: false,
                                                     currentDeviceName: "",
                                                     treeModel: null,
                                                     loadFromJson: function() { return false },
                                                     saveToJson: function() { return "" },
                                                     loadFromFile: function() { return false },
                                                     saveToFile: function() { return false },
                                                     runValidation: function() {},
                                                     newDeviceModel: function() {},
                                                     addResource: function() {},
                                                     removeSelectedNode: function() {},
                                                     validationErrors: function() { return [] },
                                                     validationWarnings: function() { return [] },
                                                     validationInfos: function() { return [] },
                                                     onTreeSelectionChanged: function() {}
                                                 })
    readonly property var componentMetadataCatalog: projectDocumentControllerRef.componentMetadataCatalog()
    readonly property var selectedComponentMetadata: selectedItem ? projectDocumentControllerRef.componentMetadataFor(selectedItem.nodeKind) : ({})
    readonly property var selectedEditableMetadataFields: metadataEditableFields(selectedComponentMetadata)
    readonly property var selectedEditableMetadataGroups: metadataEditableFieldGroups(selectedComponentMetadata)
    readonly property var inspectorBindingPropertyOptions: metadataBindablePropertyNames(selectedComponentMetadata)
    readonly property var inspectorActionTriggerOptions: metadataActionTriggerNames(selectedComponentMetadata)
    readonly property var inspectorBindingSummaryEntries: selectedItem ? bindingSummaryEntries(selectedItem) : []
    readonly property var inspectorActionSummaryEntries: selectedItem ? actionSummaryEntries(selectedItem) : []
    readonly property var designerAutomationRef: (typeof designerAutomation !== "undefined" && designerAutomation) ? designerAutomation : ({})
    property var projectTags: []
    property int selectedProjectTagIndex: -1
    property var currentProjectDocument: ({})
    property string inspectorBindingProperty: ""
    property string inspectorBindingTag: ""
    property string inspectorBindingSourcePath: ""
    property string inspectorBindingFallback: ""
    property string inspectorActionTrigger: ""
    property string inspectorActionType: "setProperty"
    property string inspectorActionTarget: ""
    property string inspectorActionProperty: ""
    property string inspectorActionValue: ""
    property var pages: []

    // 控件元数据缓存（避免遍历 libraryModel）
    property var componentMetadataMap: ({})

    function resolveComponentMetadata(kind) { return Logic.resolveComponentMetadata(kind) }


    function hasRuntimeEntry(kind) { return Logic.hasRuntimeEntry(kind) }


    readonly property color themeBase: themeIndex === 1 ? "#0a1017" : themeIndex === 2 ? "#10161f" : "#0b1320"
    readonly property color themePanel: themeIndex === 1 ? "#111b25" : themeIndex === 2 ? "#162130" : "#101a26"
    readonly property color themePanelAlt: themeIndex === 1 ? "#152232" : themeIndex === 2 ? "#1a2837" : "#162332"
    readonly property color themePanelSoft: themeIndex === 1 ? "#1a2a39" : themeIndex === 2 ? "#203243" : "#1b2c3d"
    readonly property color themeBorder: themeIndex === 1 ? "#27455e" : themeIndex === 2 ? "#30506b" : "#23425f"
    readonly property color themeHighlight: themeIndex === 1 ? "#57d1ff" : themeIndex === 2 ? "#8ec5ff" : "#4eb2ff"
    readonly property color themeAccent: themeIndex === 1 ? "#3b82f6" : themeIndex === 2 ? "#60a5fa" : "#2563eb"
    readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
    readonly property color ink: "#e6f0fb"
    readonly property color mutedInk: "#8da5bf"
    readonly property color panel: themePanel
    readonly property color panelAlt: themePanelAlt
    readonly property color panelSoft: themePanelSoft
    readonly property color border: themeBorder
    readonly property color accent: themeAccent
    readonly property color accentSoft: "#172554"
    readonly property color highlight: themeHighlight
    readonly property color canvasTone: themeBase
    readonly property color canvasGrid: themeIndex === 1 ? "#1e3d56" : themeIndex === 2 ? "#274159" : "#193750"
    readonly property color canvasFrame: themeIndex === 1 ? "#254963" : themeIndex === 2 ? "#345774" : "#234560"
    readonly property string headingFont: "Segoe UI"
    readonly property string bodyFont: "Segoe UI"
    readonly property string monoFont: "Cascadia Mono"
    readonly property var projectTagDataTypes: ["bool", "int", "double", "string"]
    readonly property string currentPageTitle: pages.length > 0 ? pages[Math.min(currentPageIndex, pages.length - 1)].title : "Page 1"
    readonly property int currentPageWidth: pages.length > 0 ? (pages[Math.min(currentPageIndex, pages.length - 1)].width || 1920) : 1920
    readonly property int currentPageHeight: pages.length > 0 ? (pages[Math.min(currentPageIndex, pages.length - 1)].height || 1080) : 1080
    readonly property string currentPageTemplateKey: pages.length > 0 ? (pages[Math.min(currentPageIndex, pages.length - 1)].templateType || "overview") : "overview"
    readonly property string currentPageTemplateLabel: templateLabel(currentPageTemplateKey)
    readonly property color currentPageBackgroundColor: pages.length > 0 && pages[Math.min(currentPageIndex, pages.length - 1)].background ? (pages[Math.min(currentPageIndex, pages.length - 1)].background.color || canvasTone) : canvasTone
    readonly property string selectedObjectSummary: selectedItem ? (selectedItem.nodeLabel + " [" + selectedItem.nodeKind + "]") : "No selection"
    readonly property string bottomPanelTitle: activeBottomPanel === "output" ? "Output" :
                                               activeBottomPanel === "problems" ? "Problems" :
                                               activeBottomPanel === "validation" ? "Validation" : "Logs"
    readonly property string bottomPanelText: activeBottomPanel === "output" ? ("> " + statusMessage + "\n> Active page: " + currentPageTitle + "  [" + currentPageTemplateLabel + "]\n> Selected: " + selectedObjectSummary) :
                                              activeBottomPanel === "problems" ? (selectedItem ? "No editor problems for the current selection.\nSelection remains editable.\nRuntime validation is out of scope for PR-B." : "No editor problems.\nSelect an object to inspect geometry and metadata.\nCanvas is ready for insertion.") :
                                              activeBottomPanel === "validation" ? ("Pages: " + pages.length + "\nTemplate: " + currentPageTemplateLabel + "\nObjects on current page: " + layerModel.count + "\nAssets indexed: " + assetModel.count) :
                                              ("[info] Designer validation stays local to qml.exe\n[info] Template-first page creation is active in PR-K\n[info] Runtime preview remains out of scope for this phase")
    readonly property var widgetFactoryKinds: ["TextLabel", "PushButton", "Indicator", "TrendChart", "BarChart", "Valve", "Tank", "Motor", "Pump", "Gauge", "IndustrialButton", "IndustrialIndicator"]




    ListModel {
        id: libraryModel
    }

    ListModel {
        id: layerModel
    }

    ListModel {
        id: pageModel
    }

    ListModel {
        id: templateModel
    }

    ListModel {
        id: assetModel
    }

    Component.onCompleted: {
        Logic.init(designerWindow, Metadata, Catalogs, Presets, ProjectIO, widgetFactory, MqttConnectionManager, designerAutomationRef)
        rebuildTemplateModel()
        rebuildLibraryModel()
        rebuildAssetModel()
        syncPageModel()
        syncProjectDocumentFromPages(pages)
        ensureLibrarySelection()
        Qt.callLater(fitCanvasToViewport)
        Qt.callLater(runAutomationScenarioIfRequested)
    }

    onPagesChanged: syncProjectDocumentFromPages(pages)

    FileDialog {
        id: openProjectDialog
        title: "Open Project"
        nameFilters: ["Huayan Project (*.hy)", "Legacy Huayan JSON (*.huayan.json)", "JSON files (*.json)"]

        onAccepted: designerWindow.openProjectFromPath(selectedFile)
    }

    FileDialog {
        id: saveProjectDialog
        title: "Save Project"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "hy"
        nameFilters: ["Huayan Project (*.hy)", "Legacy Huayan JSON (*.huayan.json)", "JSON files (*.json)"]

        onAccepted: designerWindow.saveProjectToPath(selectedFile)
    }

    FileDialog {
        id: exportPackageDialog
        title: "导出项目"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "hyr"
        nameFilters: ["Huayan Runtime Package (*.hyr)"]

        onAccepted: designerWindow.exportProjectToPath(selectedFile)
    }

    MessageDialog {
        id: messageDialog
        title: "Huayan Designer"
        text: ""
    }

    // ── Confirm page removal ──
    MessageDialog {
        id: confirmRemoveDialog
        title: "Remove Page"
        text: "Are you sure you want to remove the current page?"
        buttons: MessageDialog.Yes | MessageDialog.No
        onAccepted: {
            designerWindow.doRemoveCurrentPage()
        }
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

            Image {
                visible: (node.nodeData.properties && (node.nodeData.properties.assetSource || node.nodeData.properties.iconSource))
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.top: parent.top
                anchors.topMargin: 14
                width: 40
                height: 40
                fillMode: Image.PreserveAspectFit
                smooth: true
                opacity: 0.9
                source: node.nodeData.properties ? (node.nodeData.properties.assetSource || node.nodeData.properties.iconSource || "") : ""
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

                Text {
                    visible: node.nodeData.properties && node.nodeData.properties.templateRole !== undefined
                    text: node.nodeData.properties ? String(node.nodeData.properties.templateRole) : ""
                    color: designerWindow.mutedInk
                    font.pixelSize: 10
                    font.family: designerWindow.bodyFont
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.OpenHandCursor
                enabled: currentTool === "select" && !node.nodeLocked
                drag.target: enabled ? parent : null
                drag.minimumX: 0
                drag.minimumY: 0
                drag.maximumX: canvasDropZoneRef.width - node.width
                drag.maximumY: canvasDropZoneRef.height - node.height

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

    function slugify(text) { return Logic.slugify(text) }


    function assetRelativePath(fileName) { return Logic.assetRelativePath(fileName) }


    function assetUrl(fileName) { return Logic.assetUrl(fileName) }


    function kindUsesWidgetFactory(kind) { return Logic.kindUsesWidgetFactory(kind) }


    function kindDefaultIconFile(kind) { return Logic.kindDefaultIconFile(kind) }


    function kindDefaultSize(kind) { return Logic.kindDefaultSize(kind) }


    function templateMeta(templateKey) { return Logic.templateMeta(templateKey) }


    function templateLabel(templateKey) { return Logic.templateLabel(templateKey) }


    function assetAccent(assetCategory) { return Logic.assetAccent(assetCategory) }


    function isOverviewP0LibraryCategory(categoryName) { return Logic.isOverviewP0LibraryCategory(categoryName) }


    function isVideoP0LibraryCategory(categoryName) { return Logic.isVideoP0LibraryCategory(categoryName) }


    function isProcessP0LibraryCategory(categoryName) { return Logic.isProcessP0LibraryCategory(categoryName) }


    function isOverviewP0AssetCategory(categoryName) { return Logic.isOverviewP0AssetCategory(categoryName) }


    function isProcessP0AssetCategory(categoryName) { return Logic.isProcessP0AssetCategory(categoryName) }


    function isVideoP0AssetCategory(categoryName) { return Logic.isVideoP0AssetCategory(categoryName) }


    function isMetadataDrivenKind(kind) { return Logic.isMetadataDrivenKind(kind) }


    function normalizeMetadataCategory(categoryName) { return Logic.normalizeMetadataCategory(categoryName) }


    function metadataFill(categoryName) { return Logic.metadataFill(categoryName) }


    function metadataDetail(entry) { return Logic.metadataDetail(entry) }


    function metadataLibraryEntries() { return Logic.metadataLibraryEntries() }


    function makeDefaultPage(index, templateKey) { return Logic.makeDefaultPage(index, templateKey) }


    function rebuildTemplateModel() { return Logic.rebuildTemplateModel() }


    function rebuildLibraryModel() { return Logic.rebuildLibraryModel() }


    function rebuildAssetModel() { return Logic.rebuildAssetModel() }


    function syncPageModel() { return Logic.syncPageModel() }


    function displayPropertyName(widgetData) { return Logic.displayPropertyName(widgetData) }


    function widgetDisplayLabel(widgetData, fallbackLabel) { return Logic.widgetDisplayLabel(widgetData, fallbackLabel) }


    function setWidgetDisplayLabel(widgetData, label) { return Logic.setWidgetDisplayLabel(widgetData, label) }


    function cloneData(value) { return Logic.cloneData(value) }


    function createDesignerNodeData(kind, label, fill, x, y, width, height, extraProperties) { return Logic.createDesignerNodeData(kind, label, fill, x, y, width, height, extraProperties) }


    function templateStarterItems(templateKey) { return Logic.templateStarterItems(templateKey) }


    function normalizeProjectTag(tagData, fallbackIndex) { return Logic.normalizeProjectTag(tagData, fallbackIndex) }


    function normalizedProjectTags(tags) { return Logic.normalizedProjectTags(tags) }


    function setProjectTags(tags) { return Logic.setProjectTags(tags) }


    function addProjectTag() { return Logic.addProjectTag() }


    function removeSelectedProjectTag() { return Logic.removeSelectedProjectTag() }


    function updateSelectedProjectTag(fieldName, fieldValue) { return Logic.updateSelectedProjectTag(fieldName, fieldValue) }


    function sidebarSectionTitle() { return Logic.sidebarSectionTitle() }


    function sidebarSectionDescription() { return Logic.sidebarSectionDescription() }


    function addComponent(kind, label, fill, options) { return Logic.addComponent(kind, label, fill, options) }


    function addPresetComponent(presetGroup, kind, label, fill, options) { return Logic.addPresetComponent(presetGroup, kind, label, fill, options) }


    function ensureLibrarySelection() { return Logic.ensureLibrarySelection() }


    function selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile) { return Logic.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile) }


    function presetConfigFor(presetKind) { return Logic.presetConfigFor(presetKind) }


    function updatePresetConfig(presetKind, key, value) { return Logic.updatePresetConfig(presetKind, key, value) }


    function parsePresetInteger(text, fallbackValue, minimumValue) { return Logic.parsePresetInteger(text, fallbackValue, minimumValue) }


    // T6-1 第五刀：P0 预设插入逻辑已抽到 DesignerPresets.js，本壳仅作委托包装。
    // ctx 注入窗口级状态，保持模块无状态。
    function presetInsertContext() {
        return {
            presetConfigFor: presetConfigFor,
            addPresetComponent: addPresetComponent,
            setStatus: function(message) { statusMessage = message }
        }
    }

    function insertP0Preset(presetKind) { return Logic.insertP0Preset(presetKind) }


    function insertOverviewP0Preset(presetKind) { return Logic.insertOverviewP0Preset(presetKind) }


    function insertVideoP0Preset(presetKind) { return Logic.insertVideoP0Preset(presetKind) }


    function applyTemplateToCurrentPage(templateKey) { return Logic.applyTemplateToCurrentPage(templateKey) }


    function buildP0StarterOnCurrentPage() { return Logic.buildP0StarterOnCurrentPage() }


    function buildP0AssemblyOnCurrentPage() { return Logic.buildP0AssemblyOnCurrentPage() }


    function rebuildP0AssemblyFromPresetDefaults() { return Logic.rebuildP0AssemblyFromPresetDefaults() }


    function buildOverviewP0StarterOnCurrentPage() { return Logic.buildOverviewP0StarterOnCurrentPage() }


    function buildOverviewP0AssemblyOnCurrentPage() { return Logic.buildOverviewP0AssemblyOnCurrentPage() }


    function rebuildOverviewP0AssemblyFromPresetDefaults() { return Logic.rebuildOverviewP0AssemblyFromPresetDefaults() }


    function buildVideoP0StarterOnCurrentPage() { return Logic.buildVideoP0StarterOnCurrentPage() }


    function buildVideoP0AssemblyOnCurrentPage() { return Logic.buildVideoP0AssemblyOnCurrentPage() }


    function insertSelectedLibraryItem() { return Logic.insertSelectedLibraryItem() }


    /// @brief 从组件库面板插入一个 widget 组件（双击或拖放）
    function insertWidgetComponent(widgetType, displayName, widgetInfo) { return Logic.insertWidgetComponent(widgetType, displayName, widgetInfo) }


    /// @brief 拖放组件到画布指定位置（支持资产组件字段保留）
    function insertWidgetComponentAt(widgetInfo, dropX, dropY) { return Logic.insertWidgetComponentAt(widgetInfo, dropX, dropY) }


    function selectCanvasItem(item, message) { return Logic.selectCanvasItem(item, message) }


    function resetProject() { return Logic.resetProject() }


    /// @brief Create a new project from NewProjectDialog data.
    function createNewProject(name, author, description, version, templateKey) { return Logic.createNewProject(name, author, description, version, templateKey) }


    /// @brief Rename a page by index.
    function renamePage(index, newTitle) { return Logic.renamePage(index, newTitle) }


    /// @brief Remove current page with safety check (used by confirmRemoveDialog).
    function doRemoveCurrentPage() { return Logic.doRemoveCurrentPage() }


    /// @brief Show the confirm remove dialog for page deletion.
    function showConfirmRemoveDialog() { return Logic.showConfirmRemoveDialog() }


    function removeSelected() { return Logic.removeSelected() }


    function clearSelection() { return Logic.clearSelection() }


    function duplicateSelected() { return Logic.duplicateSelected() }


    function designerNodes() { return Logic.designerNodes() }


    function normalizeZOrder() { return Logic.normalizeZOrder() }


    function moveSelectedInZ(delta) { return Logic.moveSelectedInZ(delta) }


    function setSelectedLocked(locked) { return Logic.setSelectedLocked(locked) }


    function setSelectedVisible(visible) { return Logic.setSelectedVisible(visible) }


    function fitCanvasToViewport() { return Logic.fitCanvasToViewport() }


    function resetCanvasViewport() { return Logic.resetCanvasViewport() }


    function parseWholeNumber(text, fallbackValue) { return Logic.parseWholeNumber(text, fallbackValue) }


    function metadataEditableFields(metadata) { return Logic.metadataEditableFields(metadata) }


    function metadataFieldGroupKey(fieldName, fieldType) { return Logic.metadataFieldGroupKey(fieldName, fieldType) }


    function metadataEditableFieldGroups(metadata) { return Logic.metadataEditableFieldGroups(metadata) }


    function metadataFieldChoices(fieldType) { return Logic.metadataFieldChoices(fieldType) }


    function metadataBindablePropertyNames(metadata) { return Logic.metadataBindablePropertyNames(metadata) }


    function metadataBindableValueType(metadata, propertyName) { return Logic.metadataBindableValueType(metadata, propertyName) }


    function metadataActionTriggerNames(metadata) { return Logic.metadataActionTriggerNames(metadata) }


    function currentBindingFor(propertyName) { return Logic.currentBindingFor(propertyName) }


    function currentActionFor(triggerName) { return Logic.currentActionFor(triggerName) }


    function normalizeInspectorActionValue(rawValue) { return Logic.normalizeInspectorActionValue(rawValue) }


    function setInspectorBindingProperty(propertyName) { return Logic.setInspectorBindingProperty(propertyName) }


    function setInspectorActionTrigger(triggerName) { return Logic.setInspectorActionTrigger(triggerName) }


    function clearInspectorBindingEditor() { return Logic.clearInspectorBindingEditor() }


    function clearInspectorActionEditor() { return Logic.clearInspectorActionEditor() }


    function initializeBindingActionInspectorState() { return Logic.initializeBindingActionInspectorState() }


    function deriveBindingModels(bindingMap, existingModels, widgetId) { return Logic.deriveBindingModels(bindingMap, existingModels, widgetId) }


    function deriveActionModels(actionMap, existingModels, widgetId) { return Logic.deriveActionModels(actionMap, existingModels, widgetId) }


    function rebuildBindingsFromModels(bindingModels, fallbackBindings) { return Logic.rebuildBindingsFromModels(bindingModels, fallbackBindings) }


    function rebuildActionsFromModels(actionModels, fallbackActions) { return Logic.rebuildActionsFromModels(actionModels, fallbackActions) }


    function findItemById(nodeId) { return Logic.findItemById(nodeId) }


    function _pushUndoEntry(entry) { return Logic._pushUndoEntry(entry) }


    function _undoPropertyEdit() { return Logic._undoPropertyEdit() }


    function _redoPropertyEdit() { return Logic._redoPropertyEdit() }


    /// @brief Toggle between offline and online mode.
    /// In V0.4.3+: connects to or disconnects from MQTT broker
    /// via MqttConnectionManager. When connected, modeOnline auto-sets to true
    /// via the Connections handler on connectionStateChanged.
    function toggleDesignerMode() { return Logic.toggleDesignerMode() }


    function selectedMetadataPropertyValue(fieldName, defaultValue) { return Logic.selectedMetadataPropertyValue(fieldName, defaultValue) }


    function updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue) { return Logic.updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue) }


    function applyInspectorBinding() { return Logic.applyInspectorBinding() }


    function removeInspectorBinding(propertyName) { return Logic.removeInspectorBinding(propertyName) }


    function applyInspectorAction() { return Logic.applyInspectorAction() }


    function removeInspectorAction(triggerName) { return Logic.removeInspectorAction(triggerName) }


    function applyAutomationBinding(bindingProperty, bindingTag, bindingSourcePath) { return Logic.applyAutomationBinding(bindingProperty, bindingTag, bindingSourcePath) }


    function applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue) { return Logic.applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue) }


    function normalizeFilePath(fileUrl) { return Logic.normalizeFilePath(fileUrl) }


    // T6-1 第六刀：projectDocumentFromPages 文档装配逻辑已抽到 DesignerProjectIO.js，
    // 窗口级字段经 ctx 注入，保持模块无状态。
    function projectDocumentContext() {
        return {
            cloneData: cloneData,
            slugify: slugify,
            normalizedProjectTags: normalizedProjectTags,
            currentProjectName: currentProjectName,
            currentProjectDocument: currentProjectDocument,
            currentProjectAuthor: currentProjectAuthor,
            currentProjectDescription: currentProjectDescription,
            currentProjectCreated: currentProjectCreated,
            currentProjectModified: currentProjectModified,
            currentProjectVersion: currentProjectVersion,
            currentPageIndex: currentPageIndex,
            projectTags: projectTags,
            targetText: targetComboBox.currentText,
            themeIndex: themeIndex
        }
    }

    function projectDocumentFromPages(pageList) { return Logic.projectDocumentFromPages(pageList) }


    function syncProjectDocumentFromPages(pageList) { return Logic.syncProjectDocumentFromPages(pageList) }


    function currentProjectPages() { return Logic.currentProjectPages() }


    function collectComponents() { return Logic.collectComponents() }


    function saveCurrentPageState() { return Logic.saveCurrentPageState() }


    function loadComponents(components) { return Logic.loadComponents(components) }


    function addPage() { return Logic.addPage() }


    function addPageFromTemplate(templateKey) { return Logic.addPageFromTemplate(templateKey) }


    function removeCurrentPage() { return Logic.removeCurrentPage() }


    function switchPage(index) { return Logic.switchPage(index) }


    function buildProjectDocument() { return Logic.buildProjectDocument() }


    function saveProject() { return Logic.saveProject() }


    function saveProjectAs() { return Logic.saveProjectAs() }


    function saveProjectToPath(fileUrl) { return Logic.saveProjectToPath(fileUrl) }


    function exportProjectToPath(fileUrl) { return Logic.exportProjectToPath(fileUrl) }


    function collectReferencedResources(doc) { return Logic.collectReferencedResources(doc) }


    function exportProject() { return Logic.exportProject() }


    function openProject() { return Logic.openProject() }


    function openProjectFromPath(fileUrl) { return Logic.openProjectFromPath(fileUrl) }


    function automationArgumentValue(flagName) { return Logic.automationArgumentValue(flagName) }


    function hasAutomationFlag(flagName) { return Logic.hasAutomationFlag(flagName) }


    function runAutomationScenarioIfRequested() { return Logic.runAutomationScenarioIfRequested() }


    function exportProjectSnapshot() { return Logic.exportProjectSnapshot() }





    // PR-CE：最终覆盖 Inspector 字段标签与分组映射。
    function metadataFieldGroupLabel(groupKey) { return Logic.metadataFieldGroupLabel(groupKey) }


    function metadataFieldLabel(fieldName) { return Logic.metadataFieldLabel(fieldName) }


    function metadataDisplayLabel(fieldName) { return Logic.metadataDisplayLabel(fieldName) }


    header: DesignerComponents.DesignerHeaderToolBar {
        currentProjectName: designerWindow.currentProjectName
        currentProjectFile: designerWindow.currentProjectFile
        currentPageTitle: designerWindow.currentPageTitle
        projectDirty: designerWindow.projectDirty
        themeIndex: designerWindow.themeIndex
        leftPanelVisible: designerWindow.leftPanelVisible
        rightPanelVisible: designerWindow.rightPanelVisible
        canUndo: designerWindow.activeSidebarSection === "fbEditor"
                 ? (typeof fbCanvasController !== "undefined" && fbCanvasController ? fbCanvasController.canUndo : false)
                 : designerWindow.canUndo
        canRedo: designerWindow.activeSidebarSection === "fbEditor"
                 ? (typeof fbCanvasController !== "undefined" && fbCanvasController ? fbCanvasController.canRedo : false)
                 : designerWindow.canRedo
        modeOnline: designerWindow.modeOnline
        panelColor: designerWindow.panel
        panelAltColor: designerWindow.panelAlt
        panelSoftColor: designerWindow.panelSoft
        borderColor: designerWindow.border
        highlightColor: designerWindow.highlight
        inkColor: designerWindow.ink
        mutedInkColor: designerWindow.mutedInk
        headingFontFamily: designerWindow.headingFont
        bodyFontFamily: designerWindow.bodyFont
        onNewProjectRequested: designerWindow.resetProject()
        onOpenProjectRequested: designerWindow.openProject()
        onSaveProjectRequested: designerWindow.saveProject()
        onExportProjectRequested: designerWindow.exportProject()
        onThemeSelectionChanged: function(index) { designerWindow.themeIndex = index }
        onToggleLeftPanelRequested: designerWindow.leftPanelVisible = !designerWindow.leftPanelVisible
        onToggleRightPanelRequested: designerWindow.rightPanelVisible = !designerWindow.rightPanelVisible
        onUndoRequested: {
            if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
                fbCanvasController.undo()
            } else {
                designerWindow._undoPropertyEdit()
            }
        }
        onRedoRequested: {
            if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
                fbCanvasController.redo()
            } else {
                designerWindow._redoPropertyEdit()
            }
        }
        onToggleModeRequested: designerWindow.toggleDesignerMode()
    }

    footer: DesignerComponents.DesignerStatusBar {
        currentTool: designerWindow.currentTool
        canvasZoom: designerWindow.canvasZoom
        currentPageTitle: designerWindow.currentPageTitle
        currentPageTemplateLabel: designerWindow.currentPageTemplateLabel
        selectedLibraryLabel: designerWindow.selectedLibraryLabel
        selectedObjectSummary: designerWindow.selectedObjectSummary
        projectDirty: designerWindow.projectDirty
        hasProject: designerWindow.designerState !== "welcome"
        statusMessage: designerWindow.statusMessage
        monoFontFamily: designerWindow.monoFont
        modeOnline: designerWindow.modeOnline
    }

    StackView {
        id: mainStack
        anchors.fill: parent
        initialItem: designerState === "welcome" ? welcomePage : 
                      designerState === "overview" ? overviewPage : editorPage
        replaceEnter: Transition {
            PropertyAnimation {
                property: "opacity"
                from: 0
                to: 1
                duration: 300
            }
            PropertyAnimation {
                property: "scale"
                from: 0.95
                to: 1
                duration: 300
            }
        }
        replaceExit: Transition {
            PropertyAnimation {
                property: "opacity"
                from: 1
                to: 0
                duration: 300
            }
            PropertyAnimation {
                property: "scale"
                from: 1
                to: 0.95
                duration: 300
            }
        }

        Component {
            id: welcomePage

            DesignerComponents.DesignerWelcomePage {
                anchors.fill: parent
                panelColor: designerWindow.panel
                panelAltColor: designerWindow.panelAlt
                accentColor: designerWindow.accent
                borderColor: designerWindow.border
                inkColor: designerWindow.ink
                mutedInkColor: designerWindow.mutedInk
                headingFontFamily: designerWindow.headingFont
                bodyFontFamily: designerWindow.bodyFont

                onNewProjectRequested: designerWindow.resetProject()
                onOpenProjectRequested: designerWindow.openProject()
                onOpenSampleRequested: {
                    openProjectFromPath("file:///examples/projects/v1/huayan-v1-baseline.hy")
                }
                onOpenRecentRequested: function(filePath) {
                    openProjectFromPath("file:///" + filePath)
                }
                onRunProjectRequested: {
                    if (currentProjectFile.length > 0) {
                        statusMessage = "Running project..."
                    }
                }
            }
        }

        Component {
            id: overviewPage

            Rectangle {
                anchors.fill: parent
                color: Qt.darker(panel, 1.08)
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Back button bar
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 40
                        color: panel
                        border.width: 1
                        border.color: border

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8

                            Button {
                                text: "← 回到欢迎页"
                                implicitHeight: 28
                                flat: true
                                contentItem: Text {
                                    text: parent.text
                                    color: highlight
                                    font.pixelSize: 12
                                    font.family: "Segoe UI"
                                }
                                background: Rectangle {
                                    radius: 4
                                    color: parent.hovered ? "#1a3854" : "transparent"
                                }
                                onClicked: designerState = "welcome"
                            }

                            Item { Layout.fillWidth: true }

                            Text {
                                text: "Huayan Designer · 煤矿皮带运输总览"
                                color: muted
                                font.pixelSize: 12
                                font.family: "Segoe UI"
                                font.bold: true
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        DesignerComponents.DesignerOverviewScene {
                            id: overviewScene
                            anchors.centerIn: parent
                            width: 1920
                            height: 1080
                            scale: Math.min(parent.width / 1920, parent.height / 1080)
                            inkColor: designerWindow.ink
                            mutedInkColor: designerWindow.mutedInk
                            panelColor: designerWindow.panel
                            panelAltColor: designerWindow.panelAlt
                            panelSoftColor: designerWindow.panelSoft
                            borderColor: designerWindow.border
                            accentColor: designerWindow.accent
                            highlightColor: designerWindow.highlight
                            headingFontFamily: designerWindow.headingFont
                            bodyFontFamily: designerWindow.bodyFont
                            monoFontFamily: designerWindow.monoFont
                        }
                    }
                }
            }
        }

        Component {
            id: editorPage

            DesignerComponents.DesignerWorkspacePane {
                id: workspacePane
                anchors.fill: parent
                designerContext: designerWindow
                hasProject: designerWindow.designerState !== "welcome"
                templateModel: templateModel
                pageModel: pageModel
                layerModel: layerModel
                libraryModel: libraryModel
                assetModel: assetModel
                deviceModelEditor: deviceModelEditor
                fbCanvasController: fbCanvasController
            }
        }

        Component {
            id: onlineEditorPage

            OnlineComponents.OnlineWorkspacePane {
                id: onlinePane
                anchors.fill: parent
                panelColor: designerWindow.panel
                panelAltColor: designerWindow.panelAlt
                borderColor: designerWindow.border
                inkColor: designerWindow.ink
                mutedInkColor: designerWindow.mutedInk
                accentColor: designerWindow.accent
                headingFontFamily: designerWindow.headingFont
                monoFontFamily: designerWindow.monoFont
            }
        }
    }

    /// ── 真实控件渲染宿主 ──
    /// 替代 canvasNodeComponent：对有 runtimeEntry 的控件加载真实工业 UI 组件
    Component {
        id: realWidgetComponent

        Item {
            id: widgetHost
            required property string nodeId
            required property string nodeLabel
            required property string nodeKind
            required property var nodeData
            required property var componentMetadata
            required property var componentProperties
            required property int nodeZIndex
            required property bool nodeLocked
            required property bool nodeVisible
            property color nodeFill: "#36a2eb"

            width: 140; height: 92
            z: nodeZIndex
            visible: nodeVisible

            DesignerComponents.DesignerComponentHost {
                anchors.fill: parent
                componentMetadata: widgetHost.componentMetadata
                componentProperties: widgetHost.componentProperties
                componentKind: widgetHost.nodeKind
                fallbackFill: widgetHost.nodeFill
                selected: widgetHost.selected
            }

            // 选中高亮
            Rectangle {
                anchors.fill: parent
                anchors.margins: -2
                visible: widgetHost.selected
                color: "transparent"
                border.width: 2
                border.color: "#4eb2ff"
                radius: 4
            }

            // 锁定遮罩
            Rectangle {
                anchors.fill: parent
                visible: widgetHost.nodeLocked
                color: "#000000"
                opacity: 0.15
                radius: 4
            }
        }
    }

    /// ── Deploy dialog ──
    OnlineComponents.DeployDialog {
        id: deployDialog
        panelColor: designerWindow.panel
        borderColor: designerWindow.border
        inkColor: designerWindow.ink
        mutedInkColor: designerWindow.mutedInk
        accentColor: designerWindow.accent
        headingFontFamily: designerWindow.headingFont
        monoFontFamily: designerWindow.monoFont
        x: Math.round((designerWindow.width - width) / 2)
        y: Math.round((designerWindow.height - height) / 2)
    }

    /// ── Offline/Online status bar ──
    Rectangle {
        id: modeStatusBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 20
        color: "#0f1a25"
        visible: designerState !== "welcome" && designerState !== "overview"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 4

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: modeColor
            }

            Text {
                text: modeStatusMessage
                color: "#808080"
                font.pixelSize: 10
                font.family: "Segoe UI"
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "V0.1 — target: separated deployment"
                color: "#505050"
                font.pixelSize: 9
                font.family: "Segoe UI"
            }
        }

        ToolTip {
            parent: modeStatusBar
            visible: ma.containsMouse
            text: "V0.1 operates in offline (local-design-only) mode.\nOnline mode requires Runtime Backend connection (V0.2+)."
            delay: 300
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: designerWindow.toggleDesignerMode()
        }
    }

    Shortcut {
        sequence: "Ctrl+Z"
        enabled: canUndo
        onActivated: {
            if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
                fbCanvasController.undo()
            } else {
                _undoPropertyEdit()
            }
        }
    }
    Shortcut {
        sequence: "Ctrl+Y"
        enabled: canRedo
        onActivated: {
            if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
                fbCanvasController.redo()
            } else {
                _redoPropertyEdit()
            }
        }
    }

    Connections {
        target: designerWindow
        function onDesignerStateChanged() {
            if (designerState === "welcome") {
                mainStack.replace(welcomePage)
            } else if (designerState === "overview") {
                mainStack.replace(overviewPage)
            } else {
                mainStack.replace(modeOnline ? onlineEditorPage : editorPage)
            }
        }
    }

    Connections {
        target: MqttConnectionManager

        function onConnectionStateChanged() {
            var wasOnline = modeOnline
            modeOnline = (MqttConnectionManager.connectionState === 2)
            if (modeOnline !== wasOnline && designerState !== "welcome" && designerState !== "overview") {
                mainStack.replace(modeOnline ? onlineEditorPage : editorPage)
            }
            if (modeOnline) {
                statusMessage = "Online mode — connected to " + MqttConnectionManager.brokerUri
                OnlineConfigManager.scanRuntimes()
            } else if (MqttConnectionManager.connectionState === 0) {
                statusMessage = "Offline mode — disconnected from MQTT broker"
            }
        }

        function onBrokerReachableChanged() {
            if (MqttConnectionManager.brokerReachable && MqttConnectionManager.connectionState === 0) {
                statusMessage = "MQTT broker reachable — ready to connect"
            }
        }

        function onError(msg) {
            statusMessage = "MQTT error: " + msg
        }
    }

    DesignerDialogs.NewProjectDialog {
        id: newProjectDialog
        panelColor: panelAlt
        borderColor: border
        inkColor: ink
        mutedInkColor: mutedInk
        accentColor: accent
        headingFontFamily: headingFont
        bodyFontFamily: bodyFont

        onProjectCreated: function(name, author, description, version, templateKey) {
            currentProjectName = name
            currentProjectAuthor = author
            currentProjectDescription = description
            currentProjectVersion = version
            var now = new Date()
            var dateStr = now.toISOString().slice(0, 19).replace("T", " ")
            currentProjectCreated = dateStr
            currentProjectModified = dateStr
            pages = [makeDefaultPage(0, templateKey || "overview")]
            syncPageModel()
            currentPageIndex = 0
            selectedTemplateKey = templateKey || "overview"
            rebuildLibraryModel()
            rebuildAssetModel()
            loadComponents(pages[0].items)
            fitCanvasToViewport()
            if (designerState === "welcome" || designerState === "overview") {
                designerState = "editor"
            }
            projectDirty = true
            statusMessage = "Created project: " + name
            // Trigger save pipeline — prompt user to choose save location
            Qt.callLater(function() { saveProjectAs() })
        }

        onRejected: {
            if (pages.length === 0) {
                pages = [makeDefaultPage(0, "overview")]
                syncPageModel()
                currentPageIndex = 0
                selectedTemplateKey = "overview"
                rebuildLibraryModel()
                rebuildAssetModel()
                loadComponents(pages[0].items)
                fitCanvasToViewport()
                if (designerState === "welcome" || designerState === "overview") {
                    designerState = "editor"
                }
            }
        }
    }

}
