// ─────────────────────────────────────────────────────────────────────────────
// CLASSIFICATION: legacy-reference / non-production
//   TD-05 / #2717（HR-06 Authority 冻结）：本文件**不是** Designer 生产壳，
//   禁止作为生产 QML 入口或第二 Authority。
//   生产 QML AUTHORITY = qrc:/apps/designer/qml/app/HyDesignerApp.qml
//                        -> DesignerShell.HyDesignerShell
//   保留原因：migration-source（迁移参考材料）。启用它必须经 ADR / Atomic Task 重新裁定。
// ─────────────────────────────────────────────────────────────────────────────
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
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


import "../../../common/qml/theme" as SharedTokens
ApplicationWindow {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: designerWindow
    width: 1600
    height: 900
    visible: true
    color: themeBase
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: tokens.pageSurfaceDeep
    palette.base: tokens.colorBgBase
    palette.alternateBase: panelAlt
    palette.window: panel
    palette.highlight: highlight
    palette.highlightedText: tokens.pageSurfaceDeep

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
            return tokens.pageSuccess
        if (MqttConnectionManager.connectionState === 1)
            return tokens.pageWarningSoft
        return tokens.pageTextNeutral
    }

    property string activeBottomPanel: "output"
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
    readonly property var canvasViewportRef: workspacePane ? workspacePane.canvasViewportItem : null
    readonly property var canvasDropZoneRef: workspacePane ? workspacePane.canvasDropZoneItem : null
    readonly property var canvasItemsLayerRef: workspacePane ? workspacePane.canvasItemsLayerItem : null
    readonly property var canvasWidgetModel: workspacePane ? workspacePane.canvasWidgetModel : null
    property string selectedLibraryKind: ""
    property string selectedLibraryLabel: ""
    property string selectedLibraryCategory: ""
    property string selectedLibraryDetail: ""
    property string selectedLibrarySourceType: "widget"
    property string selectedLibraryAssetFile: ""
    property color selectedLibraryFill: tokens.pageAccentPrimary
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
    property string inspectorBindingTransformExpression: ""
    property bool inspectorBindingEnabled: true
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


    readonly property color themeBase: themeIndex === 1 ? tokens.pageSurfaceDeep : themeIndex === 2 ? tokens.pageSurfaceDeep : tokens.pageSurfaceDeep
    readonly property color themePanel: themeIndex === 1 ? tokens.colorBgBase : themeIndex === 2 ? tokens.shadowColorBase : tokens.colorBgBase
    readonly property color themePanelAlt: themeIndex === 1 ? tokens.shadowColorBase : themeIndex === 2 ? tokens.pageSurfaceRaised : tokens.shadowColorBase
    readonly property color themePanelSoft: themeIndex === 1 ? tokens.pageSurfaceRaised : themeIndex === 2 ? tokens.colorBorderSoft : tokens.pageSurfaceRaised
    readonly property color themeBorder: themeIndex === 1 ? tokens.pageSurfacePanelRaised : themeIndex === 2 ? tokens.pageSurfacePanel : tokens.pageSurfacePanelRaised
    readonly property color themeHighlight: themeIndex === 1 ? tokens.pageAccentPrimary : themeIndex === 2 ? tokens.pageAccentLight : tokens.pageAccentPrimary
    readonly property color themeAccent: themeIndex === 1 ? tokens.colorAccent : themeIndex === 2 ? tokens.pageAccentPrimary : tokens.pageAccentStrong
    readonly property color themeAlert: themeIndex === 1 ? tokens.pageWarning : themeIndex === 2 ? tokens.pageWarning : tokens.pageWarning
    readonly property color ink: tokens.pageTextPrimary
    readonly property color mutedInk: tokens.pageTextSecondary
    readonly property color panel: themePanel
    readonly property color panelAlt: themePanelAlt
    readonly property color panelSoft: themePanelSoft
    readonly property color border: themeBorder
    readonly property color accent: themeAccent
    readonly property color accentSoft: tokens.colorBgPanelAlt
    readonly property color highlight: themeHighlight
    readonly property color canvasTone: themeBase
    readonly property color canvasGrid: themeIndex === 1 ? tokens.pageSurfacePanelRaised : themeIndex === 2 ? tokens.pageSurfacePanelRaised : tokens.colorBorderSoft
    readonly property color canvasFrame: themeIndex === 1 ? tokens.pageSurfacePanelRaised : themeIndex === 2 ? tokens.pageSurfacePanel : tokens.pageSurfacePanelRaised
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

    DesignerComponents.DesignerStandardDialogs {
        id: standardDialogs
    }

    property alias openProjectDialog: standardDialogs.openProjectDialog
    property alias saveProjectDialog: standardDialogs.saveProjectDialog
    property alias exportPackageDialog: standardDialogs.exportPackageDialog
    property alias messageDialog: standardDialogs.messageDialog
    property alias confirmRemoveDialog: standardDialogs.confirmRemoveDialog

    // #1222 Round-3 finding 1/5：HR-06 冻结迁移 UX。
    // 待迁移的 legacy 路径（ordinary open 检出 legacy 时设置；转换成功后清空）。
    property string pendingMigrationPath: ""
    // #1222 Round-3 blocker 3：canonical `content`（权威真值）与 Project 身份
    // 必须跨 QML 编辑态保持——否则普通保存会丢失真实 presentation/data/
    // monitoring 事实与 Project id。它们在 canonical 打开/迁移时设置。
    property var canonicalContentCache: ({})
    property string currentProjectId: ""
    // 迁移确认对话框：先呈现「转换并打开 / 取消」，绝不自动迁移。
    property alias migrationDialog: standardDialogs.migrationDialog

    Component {
        id: canvasNodeComponent
        DesignerComponents.DesignerCanvasNode { }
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


    /// @brief #1222 Round-5：纯会话清除（无对话框副作用），供 canonical 应用路径使用。
    function clearProjectSession() { return Logic.clearProjectSession() }


    /// @brief #1222 Round-5：唯一 canonical 会话安装器（ordinary open 与迁移共用）。
    function installCanonicalProjectSession(filePath, document) { return Logic.installCanonicalProjectSession(filePath, document) }


    /// @brief #1222 Round-5：New Project 用户动作处理器（清除 canonical 会话权威）。
    function applyNewProjectCreatedPublic(name, author, description, version, templateKey) {
        return Logic.applyNewProjectCreated(designerWindow, name, author, description, version, templateKey)
    }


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
    // #1222 Round-3 finding 1：迁移 UX 入口（供 migrationDialog 调用）。
    function confirmMigrationFromPath() { return Logic.confirmMigrationFromPath() }
    function cancelMigration() { return Logic.cancelMigration() }


    function automationArgumentValue(flagName) { return Logic.automationArgumentValue(flagName) }


    function hasAutomationFlag(flagName) { return Logic.hasAutomationFlag(flagName) }


    function runAutomationScenarioIfRequested() { return Logic.runAutomationScenarioIfRequested() }


    function exportProjectSnapshot() { return Logic.exportProjectSnapshot() }





    // PR-CE：最终覆盖 Inspector 字段标签与分组映射。
    function metadataFieldGroupLabel(groupKey) { return Logic.metadataFieldGroupLabel(groupKey) }


    function metadataFieldLabel(fieldName) { return Logic.metadataFieldLabel(fieldName) }


    function metadataDisplayLabel(fieldName) { return Logic.metadataDisplayLabel(fieldName) }


    header: DesignerComponents.DesignerAppHeader { }

    footer: DesignerComponents.DesignerAppStatusBar { }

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
            DesignerComponents.DesignerWelcomePageHost { }
        }

        Component {
            id: overviewPage
            DesignerComponents.DesignerOverviewPage { }
        }

        Component {
            id: editorPage
            DesignerComponents.DesignerEditorPageHost { }
        }

        Component {
            id: onlineEditorPage
            DesignerComponents.DesignerOnlineEditorPageHost { }
        }
    }

    /// ── 真实控件渲染宿主 ──
    /// 替代 canvasNodeComponent：对有 runtimeEntry 的控件加载真实工业 UI 组件
    Component {
        id: realWidgetComponent
        DesignerComponents.DesignerRealWidgetHost { }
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
    DesignerComponents.DesignerModeStatusBar { }

    Shortcut {
        sequence: "Ctrl+Z"
        enabled: canUndo
        onActivated: Logic.onUndo(designerWindow)
    }
    Shortcut {
        sequence: "Ctrl+Y"
        enabled: canRedo
        onActivated: Logic.onRedo(designerWindow)
    }

    Connections {
        target: designerWindow
        function onDesignerStateChanged() {
            Logic.onDesignerStateChanged(designerWindow, mainStack, welcomePage, overviewPage, onlineEditorPage, editorPage)
        }
    }

    Connections {
        target: MqttConnectionManager

        function onConnectionStateChanged() {
            Logic.onMqttConnectionStateChanged(designerWindow, MqttConnectionManager, OnlineConfigManager, mainStack, onlineEditorPage, editorPage)
        }

        function onBrokerReachableChanged() {
            Logic.onMqttBrokerReachableChanged(designerWindow, MqttConnectionManager)
        }

        function onError(msg) {
            Logic.onMqttError(designerWindow, msg)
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

        onProjectCreated: Logic.applyNewProjectCreated(designerWindow, name, author, description, version, templateKey)
        onRejected: Logic.applyNewProjectRejected(designerWindow)
    }

}
