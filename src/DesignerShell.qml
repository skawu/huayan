pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window
import "../designer/qml/components" as DesignerComponents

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
    property string activeSidebarSection: "project"
    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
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
                                                             loadProject: function() { return ({}) },
                                                             componentMetadataCatalog: function() { return [] },
                                                             componentMetadataFor: function() { return ({}) }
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
    property string inspectorActionTrigger: ""
    property string inspectorActionType: "setProperty"
    property string inspectorActionTarget: ""
    property string inspectorActionProperty: ""
    property string inspectorActionValue: ""
    property var pages: [
        {
            "id": "page-1",
            "title": "Video P0 1",
            "templateType": "video-p0",
            "width": 1920,
            "height": 1080,
            "background": { "color": "#08111b" },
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
    readonly property var templateCatalog: [
        { key: "overview-p0", label: "Overview P0 Template", shortLabel: "Overview P0", description: "P0 central control overview starter for the second reference page.", background: "#08131f" },
        { key: "overview", label: "Overview Template", shortLabel: "Overview", description: "KPI and summary-first control room page.", background: "#08131f" },
        { key: "process-p0", label: "Process P0 Template", shortLabel: "Process P0", description: "P0 conveyor and transfer replication starter for the first reference page.", background: "#08141f" },
        { key: "video-p0", label: "Video P0 Template", shortLabel: "Video P0", description: "P0 joint video and monitoring starter for the third reference page.", background: "#08111b" },
        { key: "process", label: "Process Template", shortLabel: "Process", description: "Flow, equipment, and chain monitoring page.", background: "#091723" },
        { key: "detail", label: "Detail Template", shortLabel: "Detail", description: "Subsystem detail and data aggregation page.", background: "#0a1521" },
        { key: "video", label: "Video Template", shortLabel: "Video", description: "Video wall with alarms and status sidebars.", background: "#08111b" }
    ]
    readonly property var libraryCatalog: [
        { category: "Video Header", kind: "IndustrialPageHeader", label: "Video Command Header", fill: "#5d9fff", detail: "Top command header for the third P0 video page", sourceType: "designer" },
        { category: "Video Wall", kind: "IndustrialVideoTile", label: "Video Wall Tile", fill: "#5d9fff", detail: "Primary camera tile for the third P0 video page", sourceType: "designer" },
        { category: "Monitor Summary", kind: "IndustrialSideStatusPanel", label: "Monitor Summary Panel", fill: "#42d0c4", detail: "State and watch summary block for the third P0 video page", sourceType: "designer" },
        { category: "Alarm / Event", kind: "IndustrialEventList", label: "Event Queue", fill: "#ffb347", detail: "Joint event queue block for the third P0 video page", sourceType: "designer" },
        { category: "Alarm / Event", kind: "IndustrialAlarmTable", label: "Alarm Verification Table", fill: "#ffb347", detail: "Alarm verification block for the third P0 video page", sourceType: "designer" },
        { category: "Joint Monitor Strip", kind: "IndustrialSummaryStrip", label: "Joint Monitor Strip", fill: "#24c996", detail: "Bottom joint monitoring strip for the third P0 video page", sourceType: "designer" },
        { category: "P0 Video Presets", kind: "P0VideoPresetHeader", label: "Video Header Preset", fill: "#5d9fff", detail: "Command header preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetWall", label: "Video Wall Preset", fill: "#5d9fff", detail: "Six-feed video wall preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetRail", label: "Operations Rail Preset", fill: "#46d0c7", detail: "Operations rail preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetBand", label: "Joint Monitor Band Preset", fill: "#27c89f", detail: "Bottom joint monitor band preset for the third P0 video page", sourceType: "preset" },
        { category: "Overview Header", kind: "IndustrialOverviewHeaderSection", label: "Overview Header Section", fill: "#35b8ff", detail: "Top command header construct for the second P0 overview page", sourceType: "designer" },
        { category: "KPI / Summary", kind: "IndustrialOverviewKpiBand", label: "Overview KPI Band", fill: "#2ec5ff", detail: "Top KPI band construct for the second P0 overview page", sourceType: "designer" },
        { category: "Monitoring Blocks", kind: "IndustrialOverviewMainRegion", label: "Overview Main Region", fill: "#2f93ff", detail: "Central monitoring posture block for the second P0 page", sourceType: "designer" },
        { category: "Monitoring Blocks", kind: "IndustrialStatusCard", label: "Overview Status Card", fill: "#2fd6a7", detail: "Status summary card for the second P0 overview page", sourceType: "designer" },
        { category: "Status / Alarm Rails", kind: "IndustrialOverviewSummaryRail", label: "Overview Summary Rail", fill: "#ffb347", detail: "Right-side alarm and status rail for the second P0 overview page", sourceType: "designer" },
        { category: "Summary Strip", kind: "IndustrialOverviewBottomSummary", label: "Overview Bottom Summary", fill: "#24c996", detail: "Bottom overview summary strip for the second P0 page", sourceType: "designer" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetHeader", label: "Command Header Preset", fill: "#35b8ff", detail: "Command header preset for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetKpiBand", label: "KPI Band Preset", fill: "#2ec5ff", detail: "Top KPI band for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetAreaMatrix", label: "Area Matrix Preset", fill: "#2f93ff", detail: "Central overview area matrix for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetAlertRail", label: "Alert Rail Preset", fill: "#ffb347", detail: "Right-side alarm and dispatch rail for the second P0 overview page", sourceType: "preset" },
        { category: "Layout", kind: "IndustrialPageHeader", label: "IndustrialPageHeader", fill: "#35b8ff", detail: "Top banner for industrial templates", sourceType: "designer" },
        { category: "Layout", kind: "IndustrialRegionPanel", label: "IndustrialRegionPanel", fill: "#2f93ff", detail: "Section frame for process or overview areas", sourceType: "designer" },
        { category: "Layout", kind: "IndustrialSummaryStrip", label: "IndustrialSummaryStrip", fill: "#24c996", detail: "Bottom strip for operator notes and KPIs", sourceType: "designer" },
        { category: "Layout", kind: "TextLabel", label: "Text Label", fill: "#70b8ff", detail: "Annotation and labels", sourceType: "widget" },
        { category: "Monitoring", kind: "IndustrialMetricCard", label: "IndustrialMetricCard", fill: "#2ec5ff", detail: "KPI block with value and label", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialStatusCard", label: "IndustrialStatusCard", fill: "#2fd6a7", detail: "State summary or equipment health card", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialAlarmTable", label: "IndustrialAlarmTable", fill: "#ffb347", detail: "Alarm and event list region", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialTrendPanel", label: "IndustrialTrendPanel", fill: "#58ccff", detail: "Trend and summary panel", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialSideStatusPanel", label: "IndustrialSideStatusPanel", fill: "#42d0c4", detail: "Right-side condensed status stack", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialVideoTile", label: "IndustrialVideoTile", fill: "#5d9fff", detail: "Industrial monitoring tile for camera feeds", sourceType: "designer" },
        { category: "Monitoring", kind: "TrendChart", label: "Trend Chart", fill: "#45d483", detail: "Historical trend chart", sourceType: "widget" },
        { category: "Monitoring", kind: "BarChart", label: "Bar Chart", fill: "#6cc0ff", detail: "Category chart", sourceType: "widget" },
        { category: "Monitoring", kind: "Indicator", label: "Indicator", fill: "#52c7ff", detail: "Runtime-facing status indicator", sourceType: "widget" },
        { category: "Main Conveyor", kind: "IndustrialConveyorSegment", label: "IndustrialConveyorSegment", fill: "#4ed4bf", detail: "Primary belt segment for the P0 mainline replica page", sourceType: "designer" },
        { category: "Drive End / Tail End", kind: "IndustrialConveyorSegment", label: "Conveyor Head Tail", fill: "#36c7b0", detail: "Head-end or tail-end conveyor variant for the P0 replica page", sourceType: "designer" },
        { category: "Storage Bin", kind: "IndustrialSiloUnit", label: "IndustrialSiloUnit", fill: "#5dc6ff", detail: "Storage bin and silo routing block", sourceType: "designer" },
        { category: "Crusher Unit", kind: "IndustrialEquipmentBlock", label: "Crusher Unit", fill: "#ff9966", detail: "Primary crushing node for the P0 process page", sourceType: "designer" },
        { category: "Feeder Unit", kind: "IndustrialEquipmentBlock", label: "Feeder Unit", fill: "#63bfff", detail: "Feeding and discharge unit for transfer into storage routing", sourceType: "designer" },
        { category: "Transfer Chute", kind: "IndustrialFlowConnector", label: "Transfer Chute", fill: "#49b6ff", detail: "Main transfer route and chute segment", sourceType: "designer" },
        { category: "Route Marker", kind: "IndustrialStatusLight", label: "Route Marker", fill: "#4ee4a2", detail: "Route state point, interlock, or route lamp", sourceType: "designer" },
        { category: "Local Annotation", kind: "TextLabel", label: "Local Annotation", fill: "#70b8ff", detail: "Inline process note, route note, or equipment callout", sourceType: "widget" },
        { category: "P0 Presets", kind: "P0PresetMainline", label: "Mainline Conveyor Preset", fill: "#3dd3b8", detail: "Mainline belt segment with route marker for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetCrusher", label: "Crusher Station Preset", fill: "#ff9966", detail: "Crusher unit with upstream/downstream note for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetFeederTransfer", label: "Feeder Transfer Preset", fill: "#5cbcff", detail: "Feeder-to-chute transfer block for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetDualSilo", label: "Dual Silo Routing Preset", fill: "#5dc6ff", detail: "Dual storage routing structure with route markers", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetRouteAnnotation", label: "Route Annotation Preset", fill: "#70b8ff", detail: "Local route note and operator annotation strip for the P0 process page", sourceType: "preset" },
        { category: "Process", kind: "Pump", label: "Pump", fill: "#34d399", detail: "Process pump symbol", sourceType: "widget" },
        { category: "Process", kind: "Valve", label: "Valve", fill: "#ff6b6b", detail: "Valve symbol", sourceType: "widget" },
        { category: "Process", kind: "Tank", label: "Tank", fill: "#79b8ff", detail: "Tank level symbol", sourceType: "widget" },
        { category: "Process", kind: "Motor", label: "Motor", fill: "#fbbf24", detail: "Motor status symbol", sourceType: "widget" },
        { category: "Process", kind: "Gauge", label: "Gauge", fill: "#f97316", detail: "Analog gauge", sourceType: "widget" }
    ]
    readonly property var assetCatalog: [
        { category: "Overview Signals", name: "Gauge", file: "gauge.svg", fill: "#f9a64a", detail: "KPI and overview instrumentation signal" },
        { category: "Overview Signals", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Compact exception or dispatch indicator" },
        { category: "Overview Signals", name: "Panel Divider", file: "panel-divider.svg", fill: "#58a5ff", detail: "Overview framing and separation icon" },
        { category: "Overview Alerts", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm and caution signal for overview lanes" },
        { category: "Overview Alerts", name: "CCTV Camera", file: "camera-cctv-realistic.svg", fill: "#4bb7ff", detail: "Field monitoring source for overview side rails" },
        { category: "Conveying Mainline", name: "Belt Conveyor", file: "belt-conveyor-realistic.svg", fill: "#4fe0c1", detail: "Primary mainline conveyor used in the P0 process replica page" },
        { category: "Conveying Mainline", name: "Drive Motor", file: "motor-realistic.svg", fill: "#ffc857", detail: "Drive-end motor asset for mainline conveyor head or tail" },
        { category: "Conveying Mainline", name: "Feeder", file: "feeder-realistic.svg", fill: "#59c9ff", detail: "Feed splitter and discharge feeder asset" },
        { category: "Transfer / Chute", name: "Chute", file: "chute-realistic.svg", fill: "#53c2ff", detail: "Drop chute and route-transfer branch asset" },
        { category: "Transfer / Chute", name: "Flow Arrow", file: "flow-arrow.svg", fill: "#58c2ff", detail: "Directional route arrow used in transfer logic" },
        { category: "Storage", name: "Silo", file: "silo-realistic.svg", fill: "#69c7ff", detail: "Storage bin and silo body asset" },
        { category: "Crushing / Feeding", name: "Crusher", file: "crusher-realistic.svg", fill: "#ff936c", detail: "Crusher and heavy process unit asset" },
        { category: "Crushing / Feeding", name: "Feeder Drive", file: "feeder-realistic.svg", fill: "#5cbcff", detail: "Feeding unit used before transfer into storage routing" },
        { category: "Pumps & Valves", name: "Pump", file: "pump-realistic.svg", fill: "#43d2b4", detail: "Centrifugal pump and transfer unit asset" },
        { category: "Pumps & Valves", name: "Valve", file: "valve-realistic.svg", fill: "#ff7979", detail: "Manual or motorized valve asset" },
        { category: "Pumps & Valves", name: "Motor", file: "motor-realistic.svg", fill: "#ffc857", detail: "Drive motor and power unit asset" },
        { category: "Ventilation", name: "Fan", file: "fan-realistic.svg", fill: "#7fd5ff", detail: "Ventilation and airflow asset" },
        { category: "Video & Monitoring", name: "CCTV Camera", file: "camera-cctv-realistic.svg", fill: "#4bb7ff", detail: "Industrial surveillance camera asset" },
        { category: "Video & Monitoring", name: "Gauge", file: "gauge.svg", fill: "#f9a64a", detail: "Meter or KPI instrumentation icon" },
        { category: "Video & Monitoring", name: "Video Frame", file: "video-frame.svg", fill: "#58a5ff", detail: "Video tile frame overlay" },
        { category: "Video Operations", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Joint command event or dispatch indicator" },
        { category: "Video Operations", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm verification cue for the third P0 video page" },
        { category: "Route Status", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm and attention symbol for route issues" },
        { category: "Route Status", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Compact route exception or interlock badge" }
    ]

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

    function assetRelativePath(fileName) {
        if (fileName === "camera-cctv-realistic.svg"
                || fileName === "video-frame.svg"
                || fileName === "status-node.svg"
                || fileName === "alert-badge.svg"
                || fileName === "warning-triangle.svg") {
            return "../runtime/assets/icons/monitoring/" + fileName
        }
        return "../runtime/assets/icons/" + fileName
    }

    function assetUrl(fileName) {
        return Qt.resolvedUrl(assetRelativePath(fileName))
    }

    function kindUsesWidgetFactory(kind) {
        return widgetFactoryKinds.indexOf(kind) >= 0
    }

    function kindDefaultIconFile(kind) {
        switch (kind) {
        case "Conveyor":
        case "IndustrialConveyorSegment":
            return "belt-conveyor-realistic.svg"
        case "Silo":
        case "IndustrialSiloUnit":
        case "Tank":
            return "silo-realistic.svg"
        case "EquipmentBlock":
        case "IndustrialEquipmentBlock":
            return "crusher-realistic.svg"
        case "Feeder":
            return "feeder-realistic.svg"
        case "FlowConnector":
        case "IndustrialFlowConnector":
            return "flow-arrow.svg"
        case "StatusLight":
        case "IndustrialStatusLight":
        case "Indicator":
        case "IndustrialIndicator":
        case "StatusCard":
        case "IndustrialStatusCard":
            return "status-node.svg"
        case "Pump":
            return "pump-realistic.svg"
        case "Valve":
            return "valve-realistic.svg"
        case "Motor":
            return "motor-realistic.svg"
        case "Gauge":
        case "MetricCard":
        case "IndustrialMetricCard":
            return "gauge.svg"
        case "TrendPanel":
        case "IndustrialTrendPanel":
        case "TrendChart":
            return "trend-line.svg"
        case "EventTable":
        case "IndustrialAlarmTable":
        case "IndustrialEventList":
            return "warning-triangle.svg"
        case "VideoTile":
        case "IndustrialVideoTile":
            return "video-frame.svg"
        case "PageHeader":
        case "IndustrialPageHeader":
        case "SummaryStrip":
        case "IndustrialSummaryStrip":
        case "SideStatusPanel":
        case "IndustrialSideStatusPanel":
        case "RegionPanel":
        case "IndustrialRegionPanel":
            return "panel-divider.svg"
        default:
            return ""
        }
    }

    function kindDefaultSize(kind) {
        switch (kind) {
        case "PageHeader":
        case "IndustrialPageHeader":
            return { width: 520, height: 96 }
        case "SummaryStrip":
        case "IndustrialSummaryStrip":
            return { width: 420, height: 86 }
        case "RegionPanel":
        case "IndustrialRegionPanel":
            return { width: 340, height: 180 }
        case "MetricCard":
        case "IndustrialMetricCard":
        case "StatusCard":
        case "IndustrialStatusCard":
            return { width: 220, height: 116 }
        case "EventTable":
        case "IndustrialAlarmTable":
        case "IndustrialEventList":
            return { width: 420, height: 160 }
        case "TrendPanel":
        case "IndustrialTrendPanel":
            return { width: 300, height: 170 }
        case "SideStatusPanel":
        case "IndustrialSideStatusPanel":
            return { width: 280, height: 240 }
        case "VideoTile":
        case "IndustrialVideoTile":
            return { width: 280, height: 180 }
        case "Conveyor":
        case "IndustrialConveyorSegment":
            return { width: 220, height: 72 }
        case "Silo":
        case "IndustrialSiloUnit":
            return { width: 160, height: 210 }
        case "EquipmentBlock":
        case "IndustrialEquipmentBlock":
            return { width: 180, height: 116 }
        case "FlowConnector":
        case "IndustrialFlowConnector":
            return { width: 170, height: 56 }
        case "StatusLight":
        case "IndustrialStatusLight":
            return { width: 80, height: 80 }
        case "AssetIcon":
            return { width: 132, height: 108 }
        default:
            return { width: 140, height: 92 }
        }
    }

    function templateMeta(templateKey) {
        for (var i = 0; i < templateCatalog.length; ++i) {
            if (templateCatalog[i].key === templateKey) {
                return templateCatalog[i]
            }
        }
        return templateCatalog[0]
    }

    function templateLabel(templateKey) {
        return templateMeta(templateKey).label
    }

    function assetAccent(assetCategory) {
        if (assetCategory.indexOf("Video") >= 0 || assetCategory.indexOf("Camera") >= 0) return "#59a8ff"
        if (assetCategory.indexOf("Warning") >= 0 || assetCategory.indexOf("Alarm") >= 0) return "#ffb54a"
        if (assetCategory.indexOf("Motor") >= 0 || assetCategory.indexOf("Pump") >= 0) return "#44d6b3"
        return "#4bb7ff"
    }

    function isOverviewP0LibraryCategory(categoryName) {
        return categoryName === "P0 Overview Presets"
                || categoryName === "Overview Header"
                || categoryName === "KPI / Summary"
                || categoryName === "Monitoring Blocks"
                || categoryName === "Status / Alarm Rails"
                || categoryName === "Summary Strip"
    }

    function isVideoP0LibraryCategory(categoryName) {
        return categoryName === "P0 Video Presets"
                || categoryName === "Video Header"
                || categoryName === "Video Wall"
                || categoryName === "Monitor Summary"
                || categoryName === "Alarm / Event"
                || categoryName === "Joint Monitor Strip"
    }

    function isProcessP0LibraryCategory(categoryName) {
        return categoryName === "P0 Presets"
                || categoryName === "Main Conveyor"
                || categoryName === "Drive End / Tail End"
                || categoryName === "Crusher Unit"
                || categoryName === "Feeder Unit"
                || categoryName === "Transfer Chute"
                || categoryName === "Storage Bin"
                || categoryName === "Route Marker"
                || categoryName === "Local Annotation"
    }

    function isOverviewP0AssetCategory(categoryName) {
        return categoryName === "Overview Signals"
                || categoryName === "Overview Alerts"
    }

    function isProcessP0AssetCategory(categoryName) {
        return categoryName === "Conveying Mainline"
                || categoryName === "Transfer / Chute"
                || categoryName === "Storage"
                || categoryName === "Crushing / Feeding"
                || categoryName === "Route Status"
    }

    function isVideoP0AssetCategory(categoryName) {
        return categoryName === "Video & Monitoring"
                || categoryName === "Video Operations"
    }

    function isMetadataDrivenKind(kind) {
        return kind === "IndustrialConveyorSegment"
                || kind === "IndustrialEquipmentBlock"
                || kind === "IndustrialSiloUnit"
                || kind === "IndustrialVideoTile"
                || kind === "IndustrialMetricCard"
                || kind === "IndustrialAlarmTable"
    }

    function metadataFill(categoryName) {
        if (categoryName === "Main Conveyor") return "#4ed4bf"
        if (categoryName === "Crusher Unit") return "#ff9966"
        if (categoryName === "Storage Bin") return "#5dc6ff"
        if (categoryName === "Video Wall") return "#5d9fff"
        if (categoryName === "KPI / Summary") return "#2ec5ff"
        if (categoryName === "Alarm / Event") return "#ffb347"
        return "#4eb2ff"
    }

    function metadataDetail(entry) {
        return entry.designerGroup + " | " + entry.runtimeEntry
    }

    function metadataLibraryEntries() {
        var entries = []
        for (var i = 0; i < componentMetadataCatalog.length; ++i) {
            var entry = componentMetadataCatalog[i]
            entries.push({
                category: entry.category || "Metadata",
                kind: entry.type,
                label: entry.title,
                fill: metadataFill(entry.category || ""),
                detail: metadataDetail(entry),
                sourceType: "designer-metadata"
            })
        }
        return entries
    }

    function makeDefaultPage(index, templateKey) {
        var meta = templateMeta(templateKey || "overview")
        return {
            "id": "page-" + (index + 1),
            "title": meta.shortLabel + " " + (index + 1),
            "width": 1920,
            "height": 1080,
            "templateType": meta.key,
            "background": { "color": meta.background },
            "items": []
        }
    }

    function rebuildTemplateModel() {
        templateModel.clear()
        for (var i = 0; i < templateCatalog.length; ++i) {
            templateModel.append(templateCatalog[i])
        }
    }

    function rebuildLibraryModel() {
        libraryModel.clear()
        var orderedCatalog = []
        var metadataEntries = metadataLibraryEntries()
        for (var metadataIndex = 0; metadataIndex < metadataEntries.length; ++metadataIndex) {
            orderedCatalog.push(metadataEntries[metadataIndex])
        }
        for (var catalogIndex = 0; catalogIndex < libraryCatalog.length; ++catalogIndex) {
            var catalogEntry = libraryCatalog[catalogIndex]
            if (!isMetadataDrivenKind(catalogEntry.kind)) {
                orderedCatalog.push(catalogEntry)
            }
        }
        if (currentPageTemplateKey === "overview-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Overview Presets" ? -1 : (isOverviewP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Overview Presets" ? -1 : (isOverviewP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Presets" ? -1 : (isProcessP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Presets" ? -1 : (isProcessP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedCatalog.sort(function(leftEntry, rightEntry) {
                var leftPriority = leftEntry.category === "P0 Video Presets" ? -1 : (isVideoP0LibraryCategory(leftEntry.category) ? 0 : 1)
                var rightPriority = rightEntry.category === "P0 Video Presets" ? -1 : (isVideoP0LibraryCategory(rightEntry.category) ? 0 : 1)
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var i = 0; i < orderedCatalog.length; ++i) {
            var entry = Object.assign({ assetFile: "" }, orderedCatalog[i])
            libraryModel.append(entry)
        }
        var orderedAssets = assetCatalog.slice()
        if (currentPageTemplateKey === "overview-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isOverviewP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isOverviewP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isProcessP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isProcessP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isVideoP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isVideoP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var j = 0; j < orderedAssets.length; ++j) {
            var assetEntry = orderedAssets[j]
            libraryModel.append({
                category: assetEntry.category,
                kind: "AssetIcon",
                label: assetEntry.name,
                fill: assetEntry.fill,
                detail: assetEntry.detail,
                sourceType: "asset",
                assetFile: assetEntry.file
            })
        }
        if ((currentPageTemplateKey === "process-p0" || currentPageTemplateKey === "overview-p0" || currentPageTemplateKey === "video-p0") && libraryModel.count > 0) {
            var focusedEntry = libraryModel.get(0)
            selectLibraryEntry(focusedEntry.kind, focusedEntry.label, focusedEntry.fill, focusedEntry.category, focusedEntry.detail, focusedEntry.sourceType, focusedEntry.assetFile)
        }
    }

    function rebuildAssetModel() {
        assetModel.clear()
        var orderedAssets = assetCatalog.slice()
        if (currentPageTemplateKey === "overview-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isOverviewP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isOverviewP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "process-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isProcessP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isProcessP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        } else if (currentPageTemplateKey === "video-p0") {
            orderedAssets.sort(function(leftAsset, rightAsset) {
                var leftPriority = isVideoP0AssetCategory(leftAsset.category) ? 0 : 1
                var rightPriority = isVideoP0AssetCategory(rightAsset.category) ? 0 : 1
                if (leftPriority !== rightPriority) {
                    return leftPriority - rightPriority
                }
                return 0
            })
        }
        for (var i = 0; i < orderedAssets.length; ++i) {
            assetModel.append(orderedAssets[i])
        }
    }

    function syncPageModel() {
        pageModel.clear()
        for (var i = 0; i < pages.length; ++i) {
            var page = pages[i]
            pageModel.append({
                "pageName": page.title || ("Page " + (i + 1)),
                "templateName": templateLabel(page.templateType || "overview")
            })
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

    function createDesignerNodeData(kind, label, fill, x, y, width, height, extraProperties) {
        var size = kindDefaultSize(kind)
        var iconFile = (extraProperties && extraProperties.assetHint) ? extraProperties.assetHint : kindDefaultIconFile(kind)
        var properties = Object.assign({
            title: label,
            fillColor: fill
        }, extraProperties || {})
        if (!properties.iconSource && iconFile.length > 0) {
            properties.iconSource = assetUrl(iconFile)
        }

        return {
            id: "widget-" + nextComponentIndex,
            type: kind,
            x: x,
            y: y,
            width: width || size.width,
            height: height || size.height,
            properties: properties,
            bindings: {},
            actions: {}
        }
    }

    function templateStarterItems(templateKey) {
        var fill = {
            "overview-p0": "#35b8ff",
            overview: "#35b8ff",
            "process-p0": "#1fd2c4",
            process: "#33d1b1",
            detail: "#ffb462",
            "video-p0": "#5d9fff",
            video: "#5d9fff"
        }[templateKey] || "#4eb2ff"

        if (templateKey === "overview-p0") {
            return [
                createDesignerNodeData("IndustrialOverviewHeaderSection", "P0 Overview Header", fill, 48, 32, 1180, 96, { templateRole: "header", templateVariant: "overview-p0" }),
                createDesignerNodeData("IndustrialOverviewKpiBand", "Overview KPI Band", "#2ec5ff", 64, 150, 1040, 136, { templateRole: "metric", templateVariant: "overview-p0" }),
                createDesignerNodeData("IndustrialOverviewMainRegion", "P0 Overview Main Region", "#2f93ff", 64, 306, 1398, 560, { templateRole: "layout", templateVariant: "overview-p0" }),
                createDesignerNodeData("IndustrialOverviewSummaryRail", "Overview Summary Rail", "#46d0c7", 1492, 306, 286, 560, { templateRole: "monitoring", templateVariant: "overview-p0" }),
                createDesignerNodeData("IndustrialOverviewBottomSummary", "Overview Bottom Summary", "#27c89f", 64, 888, 1714, 130, { templateRole: "summary", templateVariant: "overview-p0" })
            ]
        }

        if (templateKey === "process-p0") {
            return [
                createDesignerNodeData("IndustrialPageHeader", "P0 Process Header", fill, 56, 40, 760, 96, { templateRole: "header", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialRegionPanel", "P0 Mainline Region", "#279cff", 72, 178, 1280, 530, { templateRole: "layout", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialSiloUnit", "Raw Coal Bin", "#59bfff", 104, 286, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialConveyorSegment", "CV-01", "#3dd3b8", 292, 344, 230, 74, { templateRole: "process", assetHint: "belt-conveyor-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialEquipmentBlock", "Crusher", "#ff9d6b", 540, 312, 180, 124, { templateRole: "process", assetHint: "crusher-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialConveyorSegment", "CV-02", "#3dd3b8", 736, 344, 234, 74, { templateRole: "process", assetHint: "belt-conveyor-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialEquipmentBlock", "Feeder Gate", "#59c9ff", 984, 308, 160, 124, { templateRole: "process", assetHint: "feeder-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialSiloUnit", "Silo A", "#59bfff", 1180, 250, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialSiloUnit", "Silo B", "#59bfff", 1180, 478, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialStatusLight", "Route A", "#4fe4a3", 1054, 250, 82, 82, { templateRole: "process", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialStatusLight", "Route B", "#f7b34a", 1054, 470, 82, 82, { templateRole: "process", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialSideStatusPanel", "Dispatch And Route Health", "#46d0c7", 1466, 180, 316, 328, { templateRole: "monitoring", templateVariant: "process-p0" }),
                createDesignerNodeData("IndustrialSummaryStrip", "P0 Route Notes", "#27c89f", 96, 904, 760, 92, { templateRole: "summary", templateVariant: "process-p0" })
            ]
        }

        if (templateKey === "process") {
            return [
                createDesignerNodeData("IndustrialPageHeader", "Process Header", fill, 56, 48, 600, 96, { templateRole: "header" }),
                createDesignerNodeData("IndustrialConveyorSegment", "Conveyor A", "#3dd3b8", 92, 230, 260, 72, { templateRole: "process" }),
                createDesignerNodeData("IndustrialFlowConnector", "Flow Segment", "#4bb7ff", 360, 236, 180, 56, { templateRole: "process" }),
                createDesignerNodeData("IndustrialEquipmentBlock", "Crusher Unit", "#ff9d6b", 560, 214, 180, 116, { templateRole: "process" }),
                createDesignerNodeData("IndustrialSiloUnit", "Silo 01", "#59bfff", 812, 172, 176, 212, { templateRole: "process" }),
                createDesignerNodeData("IndustrialStatusLight", "Feed State", "#4fe4a3", 1028, 206, 82, 82, { templateRole: "process" }),
                createDesignerNodeData("IndustrialSideStatusPanel", "Process Side Status", "#46d0c7", 1468, 172, 316, 328, { templateRole: "monitoring" }),
                createDesignerNodeData("IndustrialSummaryStrip", "Operator Notes", "#27c89f", 104, 900, 540, 90, { templateRole: "summary" })
            ]
        }

        if (templateKey === "detail") {
            return [
                createDesignerNodeData("IndustrialPageHeader", "Detail Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
                createDesignerNodeData("IndustrialMetricCard", "Output KPI", "#3dc7ff", 92, 206, 220, 116, { templateRole: "metric" }),
                createDesignerNodeData("IndustrialMetricCard", "Energy KPI", "#ffb462", 336, 206, 220, 116, { templateRole: "metric" }),
                createDesignerNodeData("IndustrialTrendPanel", "Subsystem Trend", "#58ccff", 92, 372, 480, 198, { templateRole: "trend" }),
                createDesignerNodeData("IndustrialAlarmTable", "Event Table", "#ffb347", 612, 372, 520, 198, { templateRole: "events" }),
                createDesignerNodeData("IndustrialSideStatusPanel", "System Summary", "#42d0c4", 1460, 172, 320, 320, { templateRole: "summary" }),
                createDesignerNodeData("IndustrialSummaryStrip", "Detail Notes", "#2cc8a0", 96, 912, 640, 90, { templateRole: "summary" })
            ]
        }

        if (templateKey === "video-p0") {
            return [
                createDesignerNodeData("IndustrialPageHeader", "P0 Video Header", fill, 56, 40, 960, 96, { templateRole: "header", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-01", "#5d9fff", 84, 178, 420, 228, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-02", "#ffb347", 84, 426, 420, 236, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-03", "#5d9fff", 526, 178, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-04", "#5d9fff", 856, 178, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-05", "#5d9fff", 526, 402, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialVideoTile", "Cam-06", "#5d9fff", 856, 402, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialAlarmTable", "Operations Rail", "#ffb347", 1260, 178, 452, 242, { templateRole: "events", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialEventList", "Event Queue", "#ffb347", 1260, 438, 452, 164, { templateRole: "events", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialSideStatusPanel", "Monitor Status", "#42d0c4", 1260, 620, 452, 180, { templateRole: "summary", templateVariant: "video-p0" }),
                createDesignerNodeData("IndustrialSummaryStrip", "Joint Monitor Band", "#2cc8a0", 84, 906, 1628, 96, { templateRole: "summary", templateVariant: "video-p0" })
            ]
        }

        if (templateKey === "video") {
            return [
                createDesignerNodeData("IndustrialPageHeader", "Video Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
                createDesignerNodeData("IndustrialVideoTile", "Camera 01", "#5d9fff", 88, 198, 300, 190, { templateRole: "video" }),
                createDesignerNodeData("IndustrialVideoTile", "Camera 02", "#5d9fff", 412, 198, 300, 190, { templateRole: "video" }),
                createDesignerNodeData("IndustrialVideoTile", "Camera 03", "#5d9fff", 88, 410, 300, 190, { templateRole: "video" }),
                createDesignerNodeData("IndustrialVideoTile", "Camera 04", "#5d9fff", 412, 410, 300, 190, { templateRole: "video" }),
                createDesignerNodeData("IndustrialAlarmTable", "Alarm Table", "#ffb347", 760, 198, 540, 240, { templateRole: "events" }),
                createDesignerNodeData("IndustrialTrendPanel", "Trend Panel", "#58ccff", 760, 470, 300, 160, { templateRole: "trend" }),
                createDesignerNodeData("IndustrialSideStatusPanel", "Side Status", "#42d0c4", 1460, 172, 320, 328, { templateRole: "summary" }),
                createDesignerNodeData("IndustrialSummaryStrip", "Video Notes", "#2cc8a0", 96, 918, 720, 88, { templateRole: "summary" })
            ]
        }

        return [
            createDesignerNodeData("IndustrialPageHeader", "Overview Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
            createDesignerNodeData("IndustrialMetricCard", "Throughput KPI", "#2ec5ff", 92, 200, 220, 116, { templateRole: "metric" }),
            createDesignerNodeData("IndustrialMetricCard", "Energy KPI", "#ffb462", 336, 200, 220, 116, { templateRole: "metric" }),
            createDesignerNodeData("IndustrialStatusCard", "Line Status", "#38d39f", 612, 200, 220, 116, { templateRole: "status" }),
            createDesignerNodeData("IndustrialRegionPanel", "Main Region", "#2f93ff", 92, 372, 640, 220, { templateRole: "layout" }),
            createDesignerNodeData("IndustrialSideStatusPanel", "Side Summary", "#42d0c4", 1460, 172, 320, 320, { templateRole: "summary" }),
            createDesignerNodeData("IndustrialSummaryStrip", "Bottom Summary", "#20c997", 96, 914, 720, 88, { templateRole: "summary" })
        ]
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
            return "Project actions, template-based pages, and workspace state."
        case "layers":
            return "Inspect the current page stacking order and selection."
        case "resources":
            return "Browse runtime SVG assets and frozen resource metadata."
        case "outline":
            return "Navigate page-level structure without leaving the canvas."
        case "preview":
            return "Keep runtime-facing template context visible without leaving the editor."
        default:
            return "Insert industrial layout blocks, monitoring components, process glyphs, and icons."
        }
    }

    function addComponent(kind, label, fill, options) {
        var insertionOptions = options || {}
        var x = insertionOptions.x !== undefined ? insertionOptions.x : (80 + (nextComponentIndex % 4) * 36)
        var y = insertionOptions.y !== undefined ? insertionOptions.y : (80 + (nextComponentIndex % 5) * 28)
        var widgetData = null

        if (insertionOptions.forceDesignerNode === true || !kindUsesWidgetFactory(kind)) {
            widgetData = createDesignerNodeData(kind, label, fill, x, y, insertionOptions.width, insertionOptions.height, insertionOptions.properties || {})
        } else {
            widgetData = widgetFactoryRef.createWidget(kind, x, y)
            if (!widgetData || !widgetData.id) {
                widgetData = createDesignerNodeData(kind, label, fill, x, y, insertionOptions.width, insertionOptions.height, insertionOptions.properties || {})
            } else {
                var nextProperties = Object.assign({}, widgetData.properties || {}, insertionOptions.properties || {})
                var defaultIconFile = kindDefaultIconFile(kind)
                if (!nextProperties.iconSource && defaultIconFile.length > 0) {
                    nextProperties.iconSource = assetUrl(defaultIconFile)
                }
                widgetData.properties = nextProperties
            }
        }

        if (!widgetData || !widgetData.id) {
            statusMessage = "Failed to create component"
            return
        }

        setWidgetDisplayLabel(widgetData, insertionOptions.instanceLabel || (label + " " + nextComponentIndex))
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
        return item
    }

    function addPresetComponent(presetGroup, kind, label, fill, options) {
        var insertionOptions = Object.assign({}, options || {})
        var nextProperties = Object.assign({}, insertionOptions.properties || {})
        nextProperties.presetGroup = presetGroup
        insertionOptions.properties = nextProperties
        insertionOptions.instanceLabel = label
        return addComponent(kind, label, fill, insertionOptions)
    }

    function ensureLibrarySelection() {
        if (selectedLibraryKind.length > 0 || libraryModel.count === 0) {
            return
        }

        var entry = libraryModel.get(0)
        selectedLibraryKind = entry.kind
        selectedLibraryLabel = entry.label
        selectedLibraryCategory = entry.category || ""
        selectedLibraryDetail = entry.detail || ""
        selectedLibrarySourceType = entry.sourceType || "widget"
        selectedLibraryAssetFile = entry.assetFile || ""
        selectedLibraryFill = entry.fill
    }

    function selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile) {
        selectedLibraryKind = kind
        selectedLibraryLabel = label
        selectedLibraryCategory = category || ""
        selectedLibraryDetail = detail || ""
        selectedLibrarySourceType = sourceType || "widget"
        selectedLibraryAssetFile = assetFile || ""
        selectedLibraryFill = fill
        statusMessage = "Library focus: " + label + (category ? (" [" + category + "]") : "")
    }

    function presetConfigFor(presetKind) {
        if (p0PresetConfigs[presetKind]) {
            return Object.assign({}, p0PresetConfigs[presetKind])
        }
        if (p0OverviewPresetConfigs[presetKind]) {
            return Object.assign({}, p0OverviewPresetConfigs[presetKind])
        }
        if (p0VideoPresetConfigs[presetKind]) {
            return Object.assign({}, p0VideoPresetConfigs[presetKind])
        }
        return ({})
    }

    function updatePresetConfig(presetKind, key, value) {
        if (p0PresetConfigs[presetKind]) {
            var processConfigs = Object.assign({}, p0PresetConfigs)
            var processPresetConfig = Object.assign({}, processConfigs[presetKind] || {})
            processPresetConfig[key] = value
            processConfigs[presetKind] = processPresetConfig
            p0PresetConfigs = processConfigs
        } else if (p0OverviewPresetConfigs[presetKind]) {
            var overviewConfigs = Object.assign({}, p0OverviewPresetConfigs)
            var overviewPresetConfig = Object.assign({}, overviewConfigs[presetKind] || {})
            overviewPresetConfig[key] = value
            overviewConfigs[presetKind] = overviewPresetConfig
            p0OverviewPresetConfigs = overviewConfigs
        } else if (p0VideoPresetConfigs[presetKind]) {
            var videoConfigs = Object.assign({}, p0VideoPresetConfigs)
            var videoPresetConfig = Object.assign({}, videoConfigs[presetKind] || {})
            videoPresetConfig[key] = value
            videoConfigs[presetKind] = videoPresetConfig
            p0VideoPresetConfigs = videoConfigs
        }
        statusMessage = "Updated preset parameter " + key
    }

    function parsePresetInteger(text, fallbackValue, minimumValue) {
        var parsed = parseInt(text)
        if (isNaN(parsed)) {
            return fallbackValue
        }
        return Math.max(minimumValue, parsed)
    }

    function insertP0Preset(presetKind) {
        var presetConfig = presetConfigFor(presetKind)
        if (presetKind === "P0PresetMainline") {
            addPresetComponent("P0 Mainline Conveyor", "IndustrialConveyorSegment", presetConfig.label, "#3dd3b8", {
                x: 248,
                y: 332,
                width: presetConfig.length,
                height: 78,
                properties: {
                    libraryCategory: "P0 Presets",
                    assetHint: "belt-conveyor-realistic.svg",
                    routeTag: presetConfig.routeTag
                }
            })
            addPresetComponent("P0 Mainline Conveyor", "IndustrialStatusLight", presetConfig.routeTag, "#4ee4a2", { x: 248 + presetConfig.length + 16, y: 320, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
            addPresetComponent("P0 Mainline Conveyor", "TextLabel", presetConfig.label + " Tag", "#70b8ff", { x: 260, y: 302, width: 188, height: 30, properties: { text: presetConfig.label + " / " + presetConfig.routeTag } })
            addPresetComponent("P0 Mainline Conveyor", "TextLabel", "Mainline Note", "#70b8ff", { x: 286, y: 420, width: 220, height: 28, properties: { text: "Main conveying backbone / drive side" } })
            statusMessage = "Inserted P0 preset Mainline Conveyor"
            return true
        }
        if (presetKind === "P0PresetCrusher") {
            addPresetComponent("P0 Crusher Station", "IndustrialEquipmentBlock", presetConfig.title, "#ff9966", { x: 520, y: 300, width: 186, height: 128, properties: { libraryCategory: "P0 Presets", assetHint: "crusher-realistic.svg" } })
            addPresetComponent("P0 Crusher Station", "TextLabel", presetConfig.title + " Note", "#70b8ff", { x: 534, y: 272, width: 168, height: 40, properties: { text: presetConfig.note } })
            addPresetComponent("P0 Crusher Station", "IndustrialStatusLight", "Crusher State", "#f7b34a", { x: 708, y: 316, width: 72, height: 72, properties: { libraryCategory: "P0 Presets" } })
            addPresetComponent("P0 Crusher Station", "TextLabel", "Crusher Link", "#70b8ff", { x: 542, y: 434, width: 190, height: 28, properties: { text: "Primary reduction / route continuity" } })
            statusMessage = "Inserted P0 preset Crusher Station"
            return true
        }
        if (presetKind === "P0PresetFeederTransfer") {
            addPresetComponent("P0 Feeder Transfer", "IndustrialEquipmentBlock", presetConfig.title, "#63bfff", { x: 900, y: 300, width: 166, height: 124, properties: { libraryCategory: "P0 Presets", assetHint: "feeder-realistic.svg" } })
            addPresetComponent("P0 Feeder Transfer", "IndustrialFlowConnector", presetConfig.note, "#49b6ff", { x: 1074, y: 308, width: 138, height: 92, properties: { libraryCategory: "P0 Presets" } })
            addPresetComponent("P0 Feeder Transfer", "TextLabel", "CH-01", "#70b8ff", { x: 1040, y: 274, width: 140, height: 30, properties: { text: presetConfig.note } })
            addPresetComponent("P0 Feeder Transfer", "IndustrialStatusLight", "Split State", "#f7b34a", { x: 1118, y: 226, width: 64, height: 64, properties: { libraryCategory: "P0 Presets" } })
            statusMessage = "Inserted P0 preset Feeder Transfer"
            return true
        }
        if (presetKind === "P0PresetDualSilo") {
            addPresetComponent("P0 Dual Silo Routing", "IndustrialSiloUnit", presetConfig.leftLabel, "#5dc6ff", { x: 1218, y: 224, width: 176, height: 212, properties: { libraryCategory: "P0 Presets", assetHint: "silo-realistic.svg" } })
            addPresetComponent("P0 Dual Silo Routing", "IndustrialSiloUnit", presetConfig.rightLabel, "#5dc6ff", { x: 1218, y: 456, width: 176, height: 212, properties: { libraryCategory: "P0 Presets", assetHint: "silo-realistic.svg" } })
            addPresetComponent("P0 Dual Silo Routing", "IndustrialStatusLight", presetConfig.routeAText, "#4ee4a2", { x: 1160, y: 250, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
            addPresetComponent("P0 Dual Silo Routing", "IndustrialStatusLight", presetConfig.routeBText, "#f7b34a", { x: 1160, y: 474, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
            addPresetComponent("P0 Dual Silo Routing", "TextLabel", "Storage Routing Note", "#70b8ff", { x: 1188, y: 188, width: 188, height: 36, properties: { text: presetConfig.routeAText + " / " + presetConfig.routeBText } })
            addPresetComponent("P0 Dual Silo Routing", "TextLabel", "Reclaim Header", "#70b8ff", { x: 1210, y: 676, width: 208, height: 30, properties: { text: "Storage / reclaim discharge unit" } })
            statusMessage = "Inserted P0 preset Dual Silo Routing"
            return true
        }
        if (presetKind === "P0PresetRouteAnnotation") {
            addPresetComponent("P0 Route Annotation", "TextLabel", presetConfig.title, "#70b8ff", { x: 932, y: 286, width: 292, height: 48, properties: { text: presetConfig.note } })
            addPresetComponent("P0 Route Annotation", "TextLabel", "Local Route Note", "#70b8ff", { x: 1012, y: 104, width: 164, height: 34, properties: { text: presetConfig.title } })
            addPresetComponent("P0 Route Annotation", "TextLabel", "Dispatch Strip", "#70b8ff", { x: 930, y: 344, width: 298, height: 34, properties: { text: "Split / route / reclaim notes" } })
            statusMessage = "Inserted P0 preset Route Annotation"
            return true
        }
        return false
    }

    function insertOverviewP0Preset(presetKind) {
        var presetConfig = presetConfigFor(presetKind)
        if (presetKind === "P0OverviewPresetHeader") {
            addPresetComponent("P0 Overview Header", "IndustrialOverviewHeaderSection", presetConfig.title, "#35b8ff", {
                x: 56,
                y: 36,
                width: 1140,
                height: 96,
                properties: {
                    libraryCategory: "P0 Overview Presets",
                    templateVariant: "overview-p0",
                    subtitle: presetConfig.subtitle
                }
            })
            addPresetComponent("P0 Overview Header", "TextLabel", "Overview Header Note", "#70b8ff", {
                x: 1232,
                y: 54,
                width: 360,
                height: 54,
                properties: { text: presetConfig.subtitle }
            })
            statusMessage = "Inserted P0 overview preset Header"
            return true
        }
        if (presetKind === "P0OverviewPresetKpiBand") {
            addPresetComponent("P0 Overview KPI Band", "IndustrialOverviewKpiBand", presetConfig.title, "#2ec5ff", {
                x: 64,
                y: 152,
                width: 928,
                height: 118,
                properties: {
                    libraryCategory: "P0 Overview Presets",
                    templateVariant: "overview-p0"
                }
            })
            addPresetComponent("P0 Overview KPI Band", "TextLabel", "KPI Band Note", "#70b8ff", {
                x: 68,
                y: 278,
                width: 460,
                height: 32,
                properties: { text: presetConfig.note }
            })
            statusMessage = "Inserted P0 overview preset KPI Band"
            return true
        }
        if (presetKind === "P0OverviewPresetAreaMatrix") {
            addPresetComponent("P0 Overview Area Matrix", "IndustrialOverviewMainRegion", presetConfig.title, "#2f93ff", {
                x: 64,
                y: 304,
                width: 1310,
                height: 520,
                properties: {
                    libraryCategory: "P0 Overview Presets",
                    templateVariant: "overview-p0"
                }
            })
            addPresetComponent("P0 Overview Area Matrix", "TextLabel", "Area Matrix Note", "#70b8ff", {
                x: 94,
                y: 520,
                width: 548,
                height: 34,
                properties: { text: presetConfig.note }
            })
            statusMessage = "Inserted P0 overview preset Area Matrix"
            return true
        }
        if (presetKind === "P0OverviewPresetAlertRail") {
            addPresetComponent("P0 Overview Alert Rail", "IndustrialOverviewSummaryRail", "Dispatch Rail", "#46d0c7", {
                x: 1408,
                y: 304,
                width: 326,
                height: 520,
                properties: {
                    libraryCategory: "P0 Overview Presets",
                    templateVariant: "overview-p0"
                }
            })
            addPresetComponent("P0 Overview Alert Rail", "TextLabel", "Alert Rail Note", "#70b8ff", {
                x: 1416,
                y: 836,
                width: 308,
                height: 34,
                properties: { text: presetConfig.note }
            })
            statusMessage = "Inserted P0 overview preset Alert Rail"
            return true
        }
        return false
    }

    function insertVideoP0Preset(presetKind) {
        var presetConfig = presetConfigFor(presetKind)
        if (presetKind === "P0VideoPresetHeader") {
            addPresetComponent("P0 Video Header", "IndustrialPageHeader", presetConfig.title, "#5d9fff", {
                x: 56,
                y: 40,
                width: 1080,
                height: 96,
                properties: {
                    subtitle: presetConfig.subtitle,
                    templateVariant: "video-p0"
                }
            })
            addPresetComponent("P0 Video Header", "TextLabel", "Video Header Note", "#70b8ff", {
                x: 1180,
                y: 56,
                width: 420,
                height: 44,
                properties: { text: presetConfig.subtitle }
            })
            statusMessage = "Inserted P0 video preset Header"
            return true
        }
        if (presetKind === "P0VideoPresetWall") {
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-01", "#5d9fff", { x: 92, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-02", "#5d9fff", { x: 466, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-03", "#5d9fff", { x: 840, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-04", "#5d9fff", { x: 92, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-05", "#5d9fff", { x: 466, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "IndustrialVideoTile", "Cam-06", "#5d9fff", { x: 840, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Wall", "TextLabel", "Video Wall Note", "#70b8ff", { x: 102, y: 646, width: 320, height: 34, properties: { text: presetConfig.note } })
            statusMessage = "Inserted P0 video preset Wall"
            return true
        }
        if (presetKind === "P0VideoPresetRail") {
            addPresetComponent("P0 Video Rail", "IndustrialSideStatusPanel", presetConfig.title, "#42d0c4", { x: 1276, y: 192, width: 432, height: 236, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Rail", "IndustrialEventList", "Event Queue", "#ffb347", { x: 1276, y: 446, width: 432, height: 160, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Rail", "IndustrialAlarmTable", "Alarm Verification", "#ffb347", { x: 1276, y: 622, width: 432, height: 188, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Rail", "TextLabel", "Operations Rail Note", "#70b8ff", { x: 1286, y: 828, width: 332, height: 34, properties: { text: presetConfig.note } })
            statusMessage = "Inserted P0 video preset Rail"
            return true
        }
        if (presetKind === "P0VideoPresetBand") {
            addPresetComponent("P0 Video Band", "IndustrialSummaryStrip", presetConfig.title, "#2cc8a0", { x: 92, y: 906, width: 1616, height: 96, properties: { templateVariant: "video-p0" } })
            addPresetComponent("P0 Video Band", "TextLabel", "Joint Band Note", "#70b8ff", { x: 106, y: 874, width: 380, height: 28, properties: { text: presetConfig.note } })
            statusMessage = "Inserted P0 video preset Band"
            return true
        }
        return false
    }

    function applyTemplateToCurrentPage(templateKey) {
        if (pages.length === 0) {
            return
        }
        saveCurrentPageState()
        var nextPages = pages.slice()
        var nextPage = Object.assign({}, nextPages[currentPageIndex])
        nextPage.templateType = templateKey
        nextPage.background = { color: templateMeta(templateKey).background }
        nextPage.items = templateStarterItems(templateKey)
        nextPages[currentPageIndex] = nextPage
        pages = nextPages
        syncPageModel()
        selectedTemplateKey = templateKey
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(nextPage.items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Applied " + templateLabel(templateKey) + " to current page"
    }

    function buildP0StarterOnCurrentPage() {
        applyTemplateToCurrentPage("process-p0")
        statusMessage = "Built P0 starter layout on current page"
    }

    function buildP0AssemblyOnCurrentPage() {
        buildP0StarterOnCurrentPage()
        insertP0Preset("P0PresetMainline")
        insertP0Preset("P0PresetCrusher")
        insertP0Preset("P0PresetFeederTransfer")
        insertP0Preset("P0PresetDualSilo")
        insertP0Preset("P0PresetRouteAnnotation")
        addPresetComponent("P0 Assembly", "TextLabel", "P0 Assembly Header", "#70b8ff", { x: 110, y: 148, width: 320, height: 34, properties: { text: "P0 MAINLINE / CRUSHING / TRANSFER / STORAGE" } })
        addPresetComponent("P0 Assembly", "TextLabel", "P0 Route Strip", "#70b8ff", { x: 930, y: 354, width: 308, height: 34, properties: { text: "Split core / Route A active / Route B standby" } })
        selectLibraryEntry("P0PresetMainline", "Mainline Conveyor Preset", "#3dd3b8", "P0 Presets", "Mainline belt segment with route marker for the P0 process page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 starter assembly with preset blocks"
    }

    function rebuildP0AssemblyFromPresetDefaults() {
        buildP0AssemblyOnCurrentPage()
        statusMessage = "Rebuilt P0 assembly using current preset defaults"
    }

    function buildOverviewP0StarterOnCurrentPage() {
        applyTemplateToCurrentPage("overview-p0")
        statusMessage = "Built P0 overview starter layout on current page"
    }

    function buildOverviewP0AssemblyOnCurrentPage() {
        buildOverviewP0StarterOnCurrentPage()
        insertOverviewP0Preset("P0OverviewPresetHeader")
        insertOverviewP0Preset("P0OverviewPresetKpiBand")
        insertOverviewP0Preset("P0OverviewPresetAreaMatrix")
        insertOverviewP0Preset("P0OverviewPresetAlertRail")
        addPresetComponent("P0 Overview Assembly", "IndustrialOverviewBottomSummary", "Overview Summary Strip", "#27c89f", {
            x: 64,
            y: 852,
            width: 1670,
            height: 110,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0"
            }
        })
        addPresetComponent("P0 Overview Assembly", "TextLabel", "P0 Overview Assembly Header", "#70b8ff", {
            x: 84,
            y: 118,
            width: 428,
            height: 32,
            properties: { text: "P0 OVERVIEW / KPI / AREA MATRIX / DISPATCH RAIL" }
        })
        selectLibraryEntry("P0OverviewPresetHeader", "Command Header Preset", "#35b8ff", "P0 Overview Presets", "Command header preset for the second P0 overview page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 overview assembly with preset blocks"
    }

    function rebuildOverviewP0AssemblyFromPresetDefaults() {
        buildOverviewP0AssemblyOnCurrentPage()
        statusMessage = "Rebuilt P0 overview assembly using current preset defaults"
    }

    function buildVideoP0StarterOnCurrentPage() {
        applyTemplateToCurrentPage("video-p0")
        statusMessage = "Built P0 video starter layout on current page"
    }

    function buildVideoP0AssemblyOnCurrentPage() {
        buildVideoP0StarterOnCurrentPage()
        insertVideoP0Preset("P0VideoPresetHeader")
        insertVideoP0Preset("P0VideoPresetWall")
        insertVideoP0Preset("P0VideoPresetRail")
        insertVideoP0Preset("P0VideoPresetBand")
        selectLibraryEntry("P0VideoPresetHeader", "Video Header Preset", "#5d9fff", "P0 Video Presets", "Command header preset for the third P0 video page", "preset", "")
        saveCurrentPageState()
        statusMessage = "Built P0 video assembly with preset blocks"
    }

    function insertSelectedLibraryItem() {
        ensureLibrarySelection()
        if (selectedLibraryKind.length === 0) {
            statusMessage = "No library component selected"
            return
        }

        if (selectedLibrarySourceType === "preset") {
            if (!insertP0Preset(selectedLibraryKind) && !insertOverviewP0Preset(selectedLibraryKind) && !insertVideoP0Preset(selectedLibraryKind)) {
                statusMessage = "Preset is not available"
            }
            return
        }

        if (selectedLibrarySourceType === "asset") {
            addComponent("AssetIcon", selectedLibraryLabel, selectedLibraryFill, {
                forceDesignerNode: true,
                width: 132,
                height: 108,
                properties: {
                    title: selectedLibraryLabel,
                    assetSource: assetUrl(selectedLibraryAssetFile),
                    assetCategory: selectedLibraryCategory
                }
            })
            statusMessage = "Inserted asset " + selectedLibraryLabel
            return
        }

        addComponent(selectedLibraryKind, selectedLibraryLabel, selectedLibraryFill, {
            properties: {
                libraryCategory: selectedLibraryCategory
            }
        })
    }

    function selectCanvasItem(item, message) {
        selectedItem = item
        initializeBindingActionInspectorState()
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
        selectedTemplateKey = "overview"
        pages = [makeDefaultPage(0, "overview")]
        syncPageModel()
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

    function metadataEditableFields(metadata) {
        var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
        var defaults = metadata && metadata.defaultProperties ? metadata.defaultProperties : ({})
        var supported = ["string", "bool", "int", "number", "double", "array"]
        var preferredOrder = ["title", "label", "statusText", "subtitle", "sectionTag", "cardWidth", "cardHeight", "cardSpacing"]
        var result = []
        var keys = []

        for (var editableKey in editable) {
            if (supported.indexOf(String(editable[editableKey])) >= 0 || String(editable[editableKey]).indexOf("choice:") === 0) {
                keys.push(editableKey)
            }
        }

        for (var i = 0; i < preferredOrder.length; ++i) {
            var key = preferredOrder[i]
            if (keys.indexOf(key) >= 0) {
                result.push({
                    name: key,
                    fieldType: String(editable[key]),
                    defaultValue: defaults[key],
                    group: metadataFieldGroupKey(key, String(editable[key])),
                    groupTitle: metadataFieldGroupLabel(metadataFieldGroupKey(key, String(editable[key])))
                })
            }
        }

        for (var keyIndex = 0; keyIndex < keys.length; ++keyIndex) {
            var fieldName = keys[keyIndex]
            var alreadyIncluded = false
            for (var resultIndex = 0; resultIndex < result.length; ++resultIndex) {
                if (result[resultIndex].name === fieldName) {
                    alreadyIncluded = true
                    break
                }
            }
            if (!alreadyIncluded) {
                result.push({
                    name: fieldName,
                    fieldType: String(editable[fieldName]),
                    defaultValue: defaults[fieldName],
                    group: metadataFieldGroupKey(fieldName, String(editable[fieldName])),
                    groupTitle: metadataFieldGroupLabel(metadataFieldGroupKey(fieldName, String(editable[fieldName])))
                })
            }
        }

        return result.slice(0, 8)
    }

    function metadataFieldGroupKey(fieldName, fieldType) {
        if (fieldName === "title" || fieldName === "label" || fieldName === "subtitle" || fieldName === "sectionTag" || fieldName === "statusText") {
            return "text"
        }
        if (fieldName === "cardWidth" || fieldName === "cardHeight" || fieldName === "cardSpacing") {
            return "layout"
        }
        if (fieldType === "bool") {
            return "status"
        }
        return "basic"
    }

    function metadataFieldGroupLabel_LegacyDuplicate_PrBa(groupKey) {
        if (groupKey === "text") {
            return "文本"
        }
        if (groupKey === "layout") {
            return "布局"
        }
        if (groupKey === "status") {
            return "状态"
        }
        return "基础"
    }

    function metadataEditableFieldGroups(metadata) {
        var fields = metadataEditableFields(metadata)
        var groupOrder = ["basic", "text", "layout", "status"]
        var grouped = []
        var groupMap = ({})

        for (var i = 0; i < fields.length; ++i) {
            var field = fields[i]
            var groupKey = metadataFieldGroupKey(field.name, field.fieldType)
            if (!groupMap[groupKey]) {
                groupMap[groupKey] = {
                    key: groupKey,
                    title: metadataFieldGroupLabel(groupKey),
                    fields: []
                }
                grouped.push(groupMap[groupKey])
            }
            groupMap[groupKey].fields.push(field)
        }

        grouped.sort(function(left, right) {
            return groupOrder.indexOf(left.key) - groupOrder.indexOf(right.key)
        })
        return grouped
    }

    function metadataDisplayLabel_LegacyDuplicate_PrBa(fieldName) {
        var labels = ({
            "title": "标题",
            "label": "标签",
            "statusText": "状态文本",
            "subtitle": "副标题",
            "sectionTag": "分区标签",
            "cardWidth": "卡片宽度",
            "cardHeight": "卡片高度",
            "cardSpacing": "卡片间距",
            "items": "条目列表",
            "rows": "行数据",
            "summaryValue": "摘要值",
            "summaryLabel": "摘要标签"
        })
        return labels[fieldName] ? labels[fieldName] : metadataFieldLabel(fieldName)
    }

    function metadataFieldLabel_LegacyDuplicate_PrBa(fieldName) {
        if (fieldName === "title") {
            return "标题"
        }
        if (fieldName === "label") {
            return "标签"
        }
        if (fieldName === "statusText") {
            return "状态文本"
        }
        if (fieldName === "subtitle") {
            return "副标题"
        }
        if (fieldName === "sectionTag") {
            return "分区标签"
        }
        if (fieldName === "cardWidth") {
            return "卡片宽度"
        }
        if (fieldName === "cardHeight") {
            return "卡片高度"
        }
        if (fieldName === "cardSpacing") {
            return "卡片间距"
        }
        if (fieldName === "items") {
            return "条目列表"
        }
        if (fieldName === "rows") {
            return "行数据"
        }
        if (fieldName === "summaryValue") {
            return "摘要值"
        }
        if (fieldName === "summaryLabel") {
            return "摘要标签"
        }
        return fieldName
    }

    function metadataFieldChoices(fieldType) {
        if (!fieldType || String(fieldType).indexOf("choice:") !== 0) {
            return []
        }
        return String(fieldType).slice(7).split("|")
    }

    function metadataBindablePropertyNames(metadata) {
        var bindables = metadata && metadata.bindableProperties ? metadata.bindableProperties : ({})
        var result = []
        for (var propertyName in bindables) {
            result.push(propertyName)
        }
        result.sort()
        return result
    }

    function metadataBindableValueType(metadata, propertyName) {
        if (!metadata || !metadata.bindableProperties || !propertyName || !metadata.bindableProperties[propertyName]) {
            return ""
        }
        var valueType = String(metadata.bindableProperties[propertyName])
        return valueType === "tag" ? "" : valueType
    }

    function metadataActionTriggerNames(metadata) {
        var triggers = []
        var actionMap = metadata && metadata.actions ? metadata.actions : ({})
        for (var actionName in actionMap) {
            if (triggers.indexOf(actionName) < 0) {
                triggers.push(actionName)
            }
        }

        var propertyNames = []
        var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
        var bindables = metadata && metadata.bindableProperties ? metadata.bindableProperties : ({})
        for (var editableName in editable) {
            if (propertyNames.indexOf(editableName) < 0) {
                propertyNames.push(editableName)
            }
        }
        for (var bindableName in bindables) {
            if (propertyNames.indexOf(bindableName) < 0) {
                propertyNames.push(bindableName)
            }
        }

        propertyNames.sort()
        for (var i = 0; i < propertyNames.length; ++i) {
            var signalName = propertyNames[i] + "Changed"
            if (triggers.indexOf(signalName) < 0) {
                triggers.push(signalName)
            }
        }

        triggers.sort()
        return triggers
    }

    function currentBindingFor(propertyName) {
        if (!selectedItem || !selectedItem.nodeData) {
            return null
        }
        var bindingMap = selectedItem.nodeData.bindings || rebuildBindingsFromModels(selectedItem.nodeData.bindingModels || [], {})
        return bindingMap[propertyName] || null
    }

    function currentActionFor(triggerName) {
        if (!selectedItem || !selectedItem.nodeData) {
            return null
        }
        var actionMap = selectedItem.nodeData.actions || rebuildActionsFromModels(selectedItem.nodeData.actionModels || [], {})
        if (!actionMap[triggerName]) {
            return null
        }
        if (Array.isArray(actionMap[triggerName])) {
            return actionMap[triggerName].length > 0 ? actionMap[triggerName][0] : null
        }
        return actionMap[triggerName]
    }

    function normalizeInspectorActionValue(rawValue) {
        var valueText = String(rawValue)
        var lowered = valueText.toLowerCase()
        if (lowered === "true") {
            return true
        }
        if (lowered === "false") {
            return false
        }
        var parsedNumber = parseFloat(valueText)
        if (!isNaN(parsedNumber) && valueText.length > 0 && String(parsedNumber) === valueText) {
            return parsedNumber
        }
        return rawValue
    }

    function setInspectorBindingProperty(propertyName) {
        inspectorBindingProperty = propertyName || ""
        var currentBinding = currentBindingFor(inspectorBindingProperty)
        inspectorBindingTag = currentBinding && currentBinding.tag ? String(currentBinding.tag) : ""
    }

    function setInspectorActionTrigger(triggerName) {
        inspectorActionTrigger = triggerName || ""
        var currentAction = currentActionFor(inspectorActionTrigger)
        inspectorActionType = currentAction && currentAction.type ? String(currentAction.type) : "setProperty"
        inspectorActionTarget = currentAction && currentAction.targetId ? String(currentAction.targetId) : ""
        inspectorActionProperty = currentAction && currentAction.property ? String(currentAction.property) : ""
        inspectorActionValue = currentAction && currentAction.value !== undefined ? String(currentAction.value) : ""
    }

    function clearInspectorBindingEditor() {
        if (!selectedItem) {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
            return
        }

        if (inspectorBindingPropertyOptions.length > 0) {
            inspectorBindingProperty = inspectorBindingPropertyOptions[0]
        } else {
            inspectorBindingProperty = ""
        }
        inspectorBindingTag = ""
    }

    function clearInspectorActionEditor() {
        if (!selectedItem) {
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
            return
        }

        if (inspectorActionTriggerOptions.length > 0) {
            inspectorActionTrigger = inspectorActionTriggerOptions[0]
        } else {
            inspectorActionTrigger = ""
        }
        inspectorActionType = "setProperty"
        inspectorActionTarget = ""
        inspectorActionProperty = ""
        inspectorActionValue = ""
    }

    function initializeBindingActionInspectorState() {
        if (!selectedItem) {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
            return
        }

        if (inspectorBindingPropertyOptions.length > 0) {
            setInspectorBindingProperty(inspectorBindingPropertyOptions[0])
        } else {
            inspectorBindingProperty = ""
            inspectorBindingTag = ""
        }

        if (inspectorActionTriggerOptions.length > 0) {
            setInspectorActionTrigger(inspectorActionTriggerOptions[0])
        } else {
            inspectorActionTrigger = ""
            inspectorActionType = "setProperty"
            inspectorActionTarget = ""
            inspectorActionProperty = ""
            inspectorActionValue = ""
        }
    }

    function metadataFieldGroupLabel(groupKey) {
        if (groupKey === "text") {
            return "文本"
        }
        if (groupKey === "layout") {
            return "布局"
        }
        if (groupKey === "status") {
            return "状态"
        }
        return "基础"
    }

    function metadataDisplayLabel(fieldName) {
        var labels = ({
            "title": "标题",
            "label": "标签",
            "statusText": "状态文本",
            "subtitle": "副标题",
            "sectionTag": "分区标签",
            "cardWidth": "卡片宽度",
            "cardHeight": "卡片高度",
            "cardSpacing": "卡片间距",
            "items": "条目列表",
            "rows": "行数据",
            "summaryValue": "摘要值",
            "summaryLabel": "摘要标签"
        })
        return labels[fieldName] ? labels[fieldName] : metadataFieldLabel(fieldName)
    }

    function metadataFieldLabel(fieldName) {
        if (fieldName === "title") {
            return "标题"
        }
        if (fieldName === "label") {
            return "标签"
        }
        if (fieldName === "statusText") {
            return "状态文本"
        }
        if (fieldName === "subtitle") {
            return "副标题"
        }
        if (fieldName === "sectionTag") {
            return "分区标签"
        }
        if (fieldName === "cardWidth") {
            return "卡片宽度"
        }
        if (fieldName === "cardHeight") {
            return "卡片高度"
        }
        if (fieldName === "cardSpacing") {
            return "卡片间距"
        }
        if (fieldName === "items") {
            return "条目列表"
        }
        if (fieldName === "rows") {
            return "行数据"
        }
        if (fieldName === "summaryValue") {
            return "摘要值"
        }
        if (fieldName === "summaryLabel") {
            return "摘要标签"
        }
        return fieldName
    }

    function deriveBindingModels(bindingMap, existingModels, widgetId) {
        var models = []
        var nextBindings = bindingMap || ({})
        var hasWeakBindings = false
        for (var bindingName in nextBindings) {
            hasWeakBindings = true
            var bindingValue = nextBindings[bindingName]
            var bindingModel = {
                id: (widgetId || "widget") + "-binding-" + bindingName,
                sourceType: "tag",
                sourceRef: "",
                sourcePath: "value",
                targetProperty: bindingName,
                transformExpression: "",
                enabled: true,
                options: {}
            }

            if (typeof bindingValue === "string") {
                bindingModel.sourceRef = bindingValue
            } else if (bindingValue && typeof bindingValue === "object") {
                bindingModel.sourceRef = bindingValue.tag || ""
                if (bindingValue.enabled !== undefined) {
                    bindingModel.enabled = bindingValue.enabled !== false
                }
                var nextOptions = {}
                if (bindingValue.fallback !== undefined) {
                    nextOptions.fallback = bindingValue.fallback
                }
                if (bindingValue.valueType !== undefined) {
                    nextOptions.valueType = bindingValue.valueType
                }
                bindingModel.options = nextOptions
            }

            models.push(bindingModel)
        }

        if (hasWeakBindings) {
            return models
        }

        return existingModels || []
    }

    function deriveActionModels(actionMap, existingModels, widgetId) {
        var models = []
        var nextActions = actionMap || ({})
        var hasWeakActions = false

        for (var signalName in nextActions) {
            hasWeakActions = true
            var signalActions = nextActions[signalName]
            var actionList = []
            if (Array.isArray(signalActions)) {
                actionList = signalActions
            } else if (signalActions && typeof signalActions === "object") {
                actionList = [signalActions]
            }

            for (var actionIndex = 0; actionIndex < actionList.length; ++actionIndex) {
                var actionValue = actionList[actionIndex]
                if (!actionValue || typeof actionValue !== "object") {
                    continue
                }

                var parameters = Object.assign({}, actionValue)
                delete parameters.type
                models.push({
                    id: (widgetId || "widget") + "-action-" + signalName + "-" + actionIndex,
                    type: actionValue.type || "",
                    title: signalName,
                    trigger: signalName,
                    enabled: actionValue.enabled !== false,
                    parameters: parameters
                })
            }
        }

        if (hasWeakActions) {
            return models
        }

        return existingModels || []
    }

    function rebuildBindingsFromModels(bindingModels, fallbackBindings) {
        if (!bindingModels || bindingModels.length === 0) {
            return fallbackBindings || ({})
        }

        var bindingMap = {}
        for (var i = 0; i < bindingModels.length; ++i) {
            var bindingModel = bindingModels[i]
            if (!bindingModel || !bindingModel.targetProperty || bindingModel.enabled === false) {
                continue
            }

            bindingMap[bindingModel.targetProperty] = {
                tag: bindingModel.sourceRef || "",
                fallback: bindingModel.options ? bindingModel.options.fallback : undefined,
                valueType: bindingModel.options ? bindingModel.options.valueType : undefined
            }
        }
        return bindingMap
    }

    function rebuildActionsFromModels(actionModels, fallbackActions) {
        if (!actionModels || actionModels.length === 0) {
            return fallbackActions || ({})
        }

        var actionMap = {}
        for (var i = 0; i < actionModels.length; ++i) {
            var actionModel = actionModels[i]
            if (!actionModel || !actionModel.trigger || actionModel.enabled === false) {
                continue
            }

            if (!actionMap[actionModel.trigger]) {
                actionMap[actionModel.trigger] = []
            }

            var actionSpec = Object.assign({}, actionModel.parameters || {})
            if (actionModel.type && actionModel.type.length > 0) {
                actionSpec.type = actionModel.type
            }
            actionMap[actionModel.trigger].push(actionSpec)
        }
        return actionMap
    }

    function selectedMetadataPropertyValue(fieldName, defaultValue) {
        if (!selectedItem) {
            return defaultValue
        }
        var properties = selectedItem.nodeData && selectedItem.nodeData.properties ? selectedItem.nodeData.properties : ({})
        if (properties[fieldName] !== undefined) {
            return properties[fieldName]
        }
        return defaultValue
    }

    function updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue) {
        if (!selectedItem) {
            return
        }

        if (!selectedItem.nodeData.properties) {
            selectedItem.nodeData.properties = {}
        }

        var nextValue = rawValue
        if (fieldType === "bool") {
            nextValue = Boolean(rawValue)
        } else if (fieldType === "int") {
            nextValue = parseWholeNumber(String(rawValue), fallbackValue !== undefined ? fallbackValue : 0)
        } else if (fieldType === "number" || fieldType === "double") {
            var parsedFloat = parseFloat(String(rawValue))
            nextValue = isNaN(parsedFloat) ? (fallbackValue !== undefined ? fallbackValue : 0) : parsedFloat
        } else if (fieldType === "array") {
            try {
                nextValue = JSON.parse(String(rawValue))
                if (!Array.isArray(nextValue)) {
                    nextValue = fallbackValue !== undefined ? fallbackValue : []
                }
            } catch (error) {
                nextValue = fallbackValue !== undefined ? fallbackValue : []
            }
        } else if (fieldType && String(fieldType).indexOf("choice:") === 0) {
            nextValue = String(rawValue)
        } else {
            nextValue = String(rawValue)
        }

        selectedItem.nodeData.properties[fieldName] = nextValue
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "已更新元数据字段 " + metadataFieldLabel(fieldName)
    }

    function applyInspectorBinding() {
        if (!selectedItem || inspectorBindingProperty.length === 0 || inspectorBindingTag.length === 0) {
            return
        }

        if (!selectedItem.nodeData.bindings) {
            selectedItem.nodeData.bindings = {}
        }

        selectedItem.nodeData.bindings[inspectorBindingProperty] = {
            tag: inspectorBindingTag,
            valueType: metadataBindableValueType(selectedComponentMetadata, inspectorBindingProperty)
        }
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "已应用绑定：" + metadataDisplayLabel(inspectorBindingProperty)
    }

    function removeInspectorBinding(propertyName) {
        if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.bindings || !propertyName || !selectedItem.nodeData.bindings[propertyName]) {
            return
        }

        delete selectedItem.nodeData.bindings[propertyName]
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        clearInspectorBindingEditor()
        statusMessage = "已删除绑定：" + metadataDisplayLabel(propertyName)
    }

    function applyInspectorAction() {
        if (!selectedItem || inspectorActionTrigger.length === 0 || inspectorActionType.length === 0) {
            return
        }

        if (!selectedItem.nodeData.actions) {
            selectedItem.nodeData.actions = {}
        }

        var actionSpec = {
            type: inspectorActionType
        }

        if (inspectorActionTarget.length > 0 && inspectorActionType !== "switchPage") {
            actionSpec.targetId = inspectorActionTarget
        }
        if (inspectorActionType === "setProperty" && inspectorActionProperty.length > 0) {
            actionSpec.property = inspectorActionProperty
        }
        if (inspectorActionType === "switchPage" && inspectorActionValue.length > 0) {
            actionSpec.pageId = inspectorActionValue
        } else if (inspectorActionType === "writeTag") {
            if (inspectorActionTarget.length > 0) {
                actionSpec.tag = inspectorActionTarget
            }
            if (inspectorActionValue.length > 0) {
                actionSpec.value = normalizeInspectorActionValue(inspectorActionValue)
            }
        } else if (inspectorActionValue.length > 0) {
            actionSpec.value = normalizeInspectorActionValue(inspectorActionValue)
        }

        selectedItem.nodeData.actions[inspectorActionTrigger] = actionSpec
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "已应用动作：" + inspectorActionTrigger
    }

    function removeInspectorAction(triggerName) {
        if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.actions || !triggerName || !selectedItem.nodeData.actions[triggerName]) {
            return
        }

        delete selectedItem.nodeData.actions[triggerName]
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        clearInspectorActionEditor()
        statusMessage = "已删除动作：" + triggerName
    }

    function applyAutomationBinding(bindingProperty, bindingTag) {
        if (!selectedItem || bindingProperty.length === 0 || bindingTag.length === 0) {
            return
        }

        if (!selectedItem.nodeData.bindings) {
            selectedItem.nodeData.bindings = {}
        }

        selectedItem.nodeData.bindings[bindingProperty] = {
            tag: bindingTag,
            valueType: metadataBindableValueType(projectDocumentControllerRef.componentMetadataFor(selectedItem.nodeKind), bindingProperty)
        }
        selectedItem.nodeData.bindingModels = deriveBindingModels(selectedItem.nodeData.bindings, selectedItem.nodeData.bindingModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Automation binding applied to " + bindingProperty
    }

    function applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue) {
        if (!selectedItem || actionTrigger.length === 0 || actionType.length === 0) {
            return
        }

        if (!selectedItem.nodeData.actions) {
            selectedItem.nodeData.actions = {}
        }

        var actionSpec = {
            type: actionType
        }
        if (actionTarget.length > 0) {
            actionSpec.targetId = actionTarget
        }
        if (actionProperty.length > 0) {
            actionSpec.property = actionProperty
        }
        if (actionValue !== undefined && String(actionValue).length > 0) {
            actionSpec.value = actionValue
        }

        selectedItem.nodeData.actions[actionTrigger] = actionSpec
        selectedItem.nodeData.actionModels = deriveActionModels(selectedItem.nodeData.actions, selectedItem.nodeData.actionModels || [], selectedItem.nodeId)
        selectedItem.syncLayer()
        projectDirty = true
        saveCurrentPageState()
        statusMessage = "Automation action applied to " + actionTrigger
    }

    function normalizeFilePath(fileUrl) {
        if (!fileUrl || fileUrl.toString().length === 0) {
            return ""
        }

        var text = fileUrl.toString()
        return text.indexOf("file:///") === 0 ? decodeURIComponent(text.substring(8)) : text
    }

    function projectDocumentFromPages(pageList) {
        var normalizedPages = cloneData(pageList || [])
        var projectId = slugify(currentProjectName)
        if (projectId.length === 0) {
            projectId = "untitled-project"
        }

        return {
            documentVersion: "1.0.0",
            documentType: "huayan-project",
            storageFormat: "json",
            project: {
                schemaVersion: "1.0.0",
                projectId: projectId,
                name: currentProjectName,
                entryPageId: normalizedPages.length > 0 ? normalizedPages[Math.min(currentPageIndex, normalizedPages.length - 1)].id : "page-1",
                designResolution: {
                    width: 1920,
                    height: 1080
                },
                tags: normalizedProjectTags(projectTags),
                pages: normalizedPages,
                theme: {
                    designerTarget: targetComboBox.currentText,
                    designerThemeIndex: themeIndex
                }
            },
            metadata: currentProjectDocument && currentProjectDocument.metadata ? cloneData(currentProjectDocument.metadata) : ({})
        }
    }

    function syncProjectDocumentFromPages(pageList) {
        currentProjectDocument = projectDocumentFromPages(pageList)
    }

    function currentProjectPages() {
        if (currentProjectDocument && currentProjectDocument.project && currentProjectDocument.project.pages) {
            return currentProjectDocument.project.pages
        }
        return []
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
            widgetData.bindingModels = deriveBindingModels(widgetData.bindings, widgetData.bindingModels || [], widgetData.id)
            widgetData.actionModels = deriveActionModels(widgetData.actions, widgetData.actionModels || [], widgetData.id)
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
        var currentPage = Object.assign({}, nextPages[currentPageIndex])
        currentPage.items = snapshot
        nextPages[currentPageIndex] = currentPage
        pages = nextPages
        syncProjectDocumentFromPages(nextPages)
    }

    function loadComponents(components) {
        while (canvasItemsLayer.children.length > 0) {
            canvasItemsLayer.children[0].destroy()
        }
        layerModel.clear()
        selectedItem = null

        for (var i = 0; i < components.length; ++i) {
            var component = components[i]
            var nodeFill = component.properties && component.properties.fillColor ? component.properties.fillColor : "#36a2eb"
            if (!(component.properties && component.properties.fillColor)) {
                for (var j = 0; j < libraryModel.count; ++j) {
                    var libraryEntry = libraryModel.get(j)
                    if (libraryEntry.kind === component.type) {
                        nodeFill = libraryEntry.fill
                        break
                    }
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
                "nodeData": Object.assign({}, component, {
                    bindings: rebuildBindingsFromModels(component.bindingModels || [], component.bindings || {}),
                    actions: rebuildActionsFromModels(component.actionModels || [], component.actions || {})
                }),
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
        addPageFromTemplate(selectedTemplateKey)
    }

    function addPageFromTemplate(templateKey) {
        saveCurrentPageState()
        var nextPages = pages.slice()
        var nextPage = makeDefaultPage(nextPages.length, templateKey)
        nextPage.items = templateStarterItems(templateKey)
        nextPages.push(nextPage)
        pages = nextPages
        syncPageModel()
        currentPageIndex = nextPages.length - 1
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(nextPage.items)
        fitCanvasToViewport()
        projectDirty = true
        statusMessage = "Added " + nextPage.title + " from " + templateLabel(templateKey)
    }

    function removeCurrentPage() {
        if (pages.length <= 1) {
            statusMessage = "At least one page is required"
            return
        }

        var nextPages = pages.slice()
        nextPages.splice(currentPageIndex, 1)
        pages = nextPages
        syncPageModel()
        currentPageIndex = Math.max(0, currentPageIndex - 1)
        selectedTemplateKey = pages[currentPageIndex].templateType || "overview"
        rebuildLibraryModel()
        rebuildAssetModel()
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
        selectedTemplateKey = pages[index].templateType || "overview"
        rebuildLibraryModel()
        rebuildAssetModel()
        loadComponents(pages[index].items)
        fitCanvasToViewport()
        statusMessage = "Switched to " + pages[index].title + " [" + templateLabel(pages[index].templateType || "overview") + "]"
    }

    function buildProjectDocument() {
        saveCurrentPageState()
        syncProjectDocumentFromPages(pages)
        return cloneData(currentProjectDocument)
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
            console.warn("Project save cancelled")
            return false
        }

        if (!projectDocumentControllerRef.saveProject(filePath, buildProjectDocument())) {
            messageDialog.text = projectDocumentControllerRef.lastError
            messageDialog.open()
            statusMessage = "Save failed"
            console.error("Project save failed", filePath, projectDocumentControllerRef.lastError)
            return false
        }

        currentProjectFile = filePath
        projectDirty = false
        statusMessage = "Saved to " + filePath
        console.log("Project saved", filePath)
        return true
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
        var projectData = document && document.project ? document.project : document
        if (!projectData.schemaVersion) {
            messageDialog.text = projectDocumentControllerRef.lastError.length > 0 ? projectDocumentControllerRef.lastError : "The selected file is not a Huayan project."
            messageDialog.open()
            statusMessage = "Open failed"
            return
        }

        resetProject()
        currentProjectFile = filePath
        currentProjectName = projectData.name || "Untitled Project"
        setProjectTags(projectData.tags || [])

        if (projectData.theme && projectData.theme.designerTarget) {
            var idx = targetComboBox.find(projectData.theme.designerTarget)
            if (idx >= 0) {
                targetComboBox.currentIndex = idx
            }
        }
        if (projectData.theme && projectData.theme.designerThemeIndex !== undefined) {
            themeIndex = projectData.theme.designerThemeIndex
        }

        pages = projectData.pages && projectData.pages.length > 0 ? projectData.pages : [
            makeDefaultPage(0, "overview")
        ]
        for (var i = 0; i < pages.length; ++i) {
            if (!pages[i].templateType) {
                pages[i].templateType = "overview"
            }
        }
        syncPageModel()
        currentPageIndex = 0
        if (projectData.entryPageId) {
            for (var pageIndex = 0; pageIndex < pages.length; ++pageIndex) {
                if (pages[pageIndex].id === projectData.entryPageId) {
                    currentPageIndex = pageIndex
                    break
                }
            }
        }
        currentPageIndex = Math.min(currentPageIndex, pages.length - 1)
        selectedTemplateKey = pages[currentPageIndex].templateType || "overview"
        loadComponents(pages[currentPageIndex].items || [])
        fitCanvasToViewport()
        syncProjectDocumentFromPages(pages)

        projectDirty = false
        statusMessage = "Opened " + filePath
    }

    function automationArgumentValue(flagName) {
        var args = Qt.application.arguments || []
        for (var i = 0; i < args.length - 1; ++i) {
            if (args[i] === flagName) {
                return args[i + 1]
            }
        }
        return ""
    }

    function hasAutomationFlag(flagName) {
        var args = Qt.application.arguments || []
        return args.indexOf(flagName) >= 0
    }

    function runAutomationScenarioIfRequested() {
        var savePath = designerAutomationRef && designerAutomationRef.savePath ? String(designerAutomationRef.savePath) : automationArgumentValue("--automation-save")
        if (savePath.length === 0) {
            return
        }
        console.log("Automation scenario started", savePath)
        var templateKey = designerAutomationRef && designerAutomationRef.templateKey ? String(designerAutomationRef.templateKey) : automationArgumentValue("--automation-template")
        var componentKind = designerAutomationRef && designerAutomationRef.componentKind ? String(designerAutomationRef.componentKind) : automationArgumentValue("--automation-component")
        var fieldName = designerAutomationRef && designerAutomationRef.fieldName ? String(designerAutomationRef.fieldName) : automationArgumentValue("--automation-field")
        var fieldValue = designerAutomationRef && designerAutomationRef.fieldValue ? designerAutomationRef.fieldValue : automationArgumentValue("--automation-value")
        var bindingProperty = designerAutomationRef && designerAutomationRef.bindingProperty ? String(designerAutomationRef.bindingProperty) : automationArgumentValue("--automation-binding-property")
        var bindingTag = designerAutomationRef && designerAutomationRef.bindingTag ? String(designerAutomationRef.bindingTag) : automationArgumentValue("--automation-binding-tag")
        var actionTrigger = designerAutomationRef && designerAutomationRef.actionTrigger ? String(designerAutomationRef.actionTrigger) : automationArgumentValue("--automation-action-trigger")
        var actionType = designerAutomationRef && designerAutomationRef.actionType ? String(designerAutomationRef.actionType) : automationArgumentValue("--automation-action-type")
        var actionTarget = designerAutomationRef && designerAutomationRef.actionTarget ? String(designerAutomationRef.actionTarget) : automationArgumentValue("--automation-action-target")
        var actionProperty = designerAutomationRef && designerAutomationRef.actionProperty ? String(designerAutomationRef.actionProperty) : automationArgumentValue("--automation-action-property")
        var actionValue = designerAutomationRef && designerAutomationRef.actionValue ? designerAutomationRef.actionValue : automationArgumentValue("--automation-action-value")

        if (templateKey.length > 0) {
            applyTemplateToCurrentPage(templateKey)
        }

        if (componentKind.length > 0) {
            for (var i = 0; i < libraryModel.count; ++i) {
                var entry = libraryModel.get(i)
                if (entry.kind === componentKind) {
                    selectLibraryEntry(entry.kind, entry.label, entry.fill, entry.category, entry.detail, entry.sourceType, entry.assetFile || "")
                    break
                }
            }
            insertSelectedLibraryItem()
        }

        if (fieldName.length > 0 && selectedItem) {
            var metadata = projectDocumentControllerRef.componentMetadataFor(selectedItem.nodeKind)
            var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
            var fieldType = editable[fieldName] ? String(editable[fieldName]) : "string"
            updateSelectedMetadataProperty(fieldName, fieldType, fieldValue, undefined)
        }

        if (bindingProperty.length > 0 && bindingTag.length > 0) {
            applyAutomationBinding(bindingProperty, bindingTag)
        }

        if (actionTrigger.length > 0 && actionType.length > 0) {
            applyAutomationAction(actionTrigger, actionType, actionTarget, actionProperty, actionValue)
        }

        var saveSucceeded = saveProjectToPath(savePath)
        console.log("Automation scenario finished", saveSucceeded)
        Qt.quit()
    }

    function exportProjectSnapshot() {
        messageDialog.text = JSON.stringify(buildProjectDocument(), null, 2)
        messageDialog.open()
        statusMessage = "Project snapshot generated"
    }


    component ToolbarButton: Button {
        id: toolbarButton
        implicitHeight: 34
        implicitWidth: 96
        padding: 0

        contentItem: Text {
            text: toolbarButton.text
            color: toolbarButton.down ? "#08111b" : "#dbe6f3"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
            font.family: designerWindow.bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: toolbarButton.down ? designerWindow.highlight
                : toolbarButton.hovered ? Qt.lighter(designerWindow.panelSoft, 1.08)
                : designerWindow.panel
            border.width: 1
            border.color: toolbarButton.down ? Qt.lighter(designerWindow.highlight, 1.15) : designerWindow.border
        }
    }

    component CanvasButton: Button {
        id: canvasButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: canvasButton.text
            color: canvasButton.enabled ? "#d7e2ef" : "#5e7389"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: designerWindow.bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: canvasButton.hovered ? Qt.lighter(designerWindow.panelSoft, 1.05) : designerWindow.panel
            border.width: 1
            border.color: canvasButton.enabled ? designerWindow.border : "#162634"
        }
    }

    component StyledComboBox: ComboBox {
        id: styledComboBox
        implicitHeight: 38

        delegate: ItemDelegate {
            id: comboDelegate
            required property var modelData
            width: styledComboBox.width
            contentItem: Text {
                text: comboDelegate.modelData
                color: designerWindow.ink
                font.pixelSize: 12
                font.family: designerWindow.bodyFont
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: comboDelegate.highlighted ? designerWindow.panelSoft : designerWindow.panel
            }
        }

        contentItem: Text {
            leftPadding: 12
            rightPadding: 28
            text: styledComboBox.displayText
            color: designerWindow.ink
            font.pixelSize: 12
            font.family: designerWindow.bodyFont
            verticalAlignment: Text.AlignVCenter
        }

        indicator: Canvas {
            x: styledComboBox.width - width - 12
            y: styledComboBox.topPadding + (styledComboBox.availableHeight - height) / 2
            width: 10
            height: 6
            contextType: "2d"
            onPaint: {
                context.reset()
                context.moveTo(0, 0)
                context.lineTo(width, 0)
                context.lineTo(width / 2, height)
                context.closePath()
                context.fillStyle = designerWindow.highlight
                context.fill()
            }
        }

        background: Rectangle {
            radius: 10
            color: designerWindow.panel
            border.width: 1
            border.color: designerWindow.border
        }

        popup: Popup {
            y: styledComboBox.height + 4
            width: styledComboBox.width
            padding: 4
            background: Rectangle {
                radius: 12
                color: designerWindow.panelAlt
                border.width: 1
                border.color: designerWindow.border
            }
            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: styledComboBox.popup.visible ? styledComboBox.delegateModel : null
                currentIndex: styledComboBox.highlightedIndex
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
            Label { text: "Template  " + currentPageTemplateLabel; color: "#9fb3c8"; font.pixelSize: 11; font.family: monoFont }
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
                            Layout.fillHeight: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    CanvasButton { text: "New"; Layout.fillWidth: true; onClicked: designerWindow.resetProject() }
                                    CanvasButton { text: "Open"; Layout.fillWidth: true; onClicked: designerWindow.openProject() }
                                    CanvasButton { text: "Save"; Layout.fillWidth: true; onClicked: saveProject() }
                                }

                                DesignerComponents.DesignerTemplateEntryPanel {
                                    templateModel: designerWindow.templateModel
                                    selectedTemplateKey: designerWindow.selectedTemplateKey
                                    selectedTemplateLabel: designerWindow.templateLabel(designerWindow.selectedTemplateKey)
                                    selectedTemplateDescription: designerWindow.templateMeta(designerWindow.selectedTemplateKey).description
                                    selectedTemplateShortLabel: designerWindow.templateMeta(designerWindow.selectedTemplateKey).shortLabel
                                    panelAltColor: designerWindow.panelAlt
                                    panelColor: designerWindow.panel
                                    panelSoftColor: designerWindow.panelSoft
                                    borderColor: designerWindow.border
                                    highlightColor: designerWindow.highlight
                                    inkColor: designerWindow.ink
                                    mutedInkColor: designerWindow.mutedInk
                                    headingFontFamily: designerWindow.headingFont
                                    bodyFontFamily: designerWindow.bodyFont
                                    onSelectedTemplateKeyChangedByUser: function(templateKey) {
                                        designerWindow.selectedTemplateKey = templateKey
                                    }
                                    onCreateTemplatePageRequested: designerWindow.addPageFromTemplate(designerWindow.selectedTemplateKey)
                                    onBuildOverviewStarterRequested: designerWindow.buildOverviewP0StarterOnCurrentPage()
                                    onBuildVideoStarterRequested: designerWindow.buildVideoP0StarterOnCurrentPage()
                                    onBuildOverviewAssemblyRequested: designerWindow.buildOverviewP0AssemblyOnCurrentPage()
                                    onBuildVideoAssemblyRequested: designerWindow.buildVideoP0AssemblyOnCurrentPage()
                                    onBuildProcessStarterRequested: designerWindow.buildP0StarterOnCurrentPage()
                                    onBuildProcessAssemblyRequested: designerWindow.buildP0AssemblyOnCurrentPage()
                                }

                                Repeater {
                                    model: pageModel

                                    delegate: Rectangle {
                                        required property int index
                                        required property string pageName
                                        required property string templateName
                                        Layout.fillWidth: true
                                        implicitHeight: 46
                                        radius: 10
                                        color: index === designerWindow.currentPageIndex ? Qt.darker(accentSoft, 1.03) : panelAlt
                                        border.width: 1
                                        border.color: index === designerWindow.currentPageIndex ? accent : border

                                        Column {
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.leftMargin: 12
                                            anchors.rightMargin: 12
                                            spacing: 2

                                            Text {
                                                text: pageName
                                                color: ink
                                                font.pixelSize: 12
                                                font.family: bodyFont
                                            }

                                            Text {
                                                text: templateName
                                                color: mutedInk
                                                font.pixelSize: 10
                                                font.family: bodyFont
                                            }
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
                                    implicitHeight: 92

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
                                            text: selectedLibraryCategory.length > 0 ? (selectedLibraryCategory + "  |  " + selectedLibraryDetail) : "Select a row to focus insertion."
                                            color: mutedInk
                                            font.pixelSize: 10
                                            wrapMode: Text.WordWrap
                                            font.family: bodyFont
                                            Layout.fillWidth: true
                                        }

                                        Text {
                                            text: "Page template: " + currentPageTemplateLabel
                                            color: accent
                                            font.pixelSize: 10
                                            font.family: bodyFont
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

                                Rectangle {
                                    visible: selectedLibrarySourceType === "preset"
                                    Layout.fillWidth: true
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border
                                    implicitHeight: 182

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 6

                                        Text {
                                            text: "Preset Parameters"
                                            color: ink
                                            font.pixelSize: 12
                                            font.bold: true
                                            font.family: headingFont
                                        }

                                        Text {
                                            text: "These defaults are applied when the P0 preset inserts its preassembled structure."
                                            color: mutedInk
                                            font.pixelSize: 10
                                            wrapMode: Text.WordWrap
                                            font.family: bodyFont
                                            Layout.fillWidth: true
                                        }

                                        CanvasButton {
                                            visible: selectedLibrarySourceType === "preset"
                                            text: "Insert Selected Preset"
                                            Layout.fillWidth: true
                                            onClicked: designerWindow.insertSelectedLibraryItem()
                                        }

                                        CanvasButton {
                                            visible: currentPageTemplateKey === "video-p0"
                                            text: "Build P0 Video Assembly"
                                            Layout.fillWidth: true
                                            onClicked: designerWindow.buildVideoP0AssemblyOnCurrentPage()
                                        }

                                        CanvasButton {
                                            visible: currentPageTemplateKey === "overview-p0"
                                            text: "Rebuild P0 Overview Assembly"
                                            Layout.fillWidth: true
                                            onClicked: designerWindow.rebuildOverviewP0AssemblyFromPresetDefaults()
                                        }

                                        CanvasButton {
                                            visible: currentPageTemplateKey === "process-p0"
                                            text: "Rebuild P0 Assembly"
                                            Layout.fillWidth: true
                                            onClicked: designerWindow.rebuildP0AssemblyFromPresetDefaults()
                                        }

                                        DesignerComponents.DesignerPresetStatusCards {
                                            Layout.fillWidth: true
                                            pageTemplateKey: currentPageTemplateKey
                                            selectedLibrarySourceType: selectedLibrarySourceType
                                            inkColor: ink
                                            mutedInkColor: mutedInk
                                            panelColor: panel
                                            borderColor: border
                                            headingFontFamily: headingFont
                                            bodyFontFamily: bodyFont
                                        }

                                        ColumnLayout {
                                            visible: selectedLibraryKind === "P0OverviewPresetHeader"
                                            Layout.fillWidth: true
                                            spacing: 4

                                            Label { text: "Title"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor("P0OverviewPresetHeader").title || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig("P0OverviewPresetHeader", "title", text)
                                            }

                                            Label { text: "Subtitle"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor("P0OverviewPresetHeader").subtitle || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig("P0OverviewPresetHeader", "subtitle", text)
                                            }
                                        }

                                        ColumnLayout {
                                            visible: selectedLibraryKind === "P0OverviewPresetKpiBand" || selectedLibraryKind === "P0OverviewPresetAreaMatrix" || selectedLibraryKind === "P0OverviewPresetAlertRail"
                                            Layout.fillWidth: true
                                            spacing: 4

                                            Label { text: "Title"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor(selectedLibraryKind).title || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig(selectedLibraryKind, "title", text)
                                            }

                                            Label { text: "Note"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor(selectedLibraryKind).note || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig(selectedLibraryKind, "note", text)
                                            }
                                        }

                                        ColumnLayout {
                                            visible: selectedLibraryKind === "P0PresetMainline"
                                            Layout.fillWidth: true
                                            spacing: 4

                                            Label { text: "Label"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor("P0PresetMainline").label
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig("P0PresetMainline", "label", text)
                                            }

                                            RowLayout {
                                                Layout.fillWidth: true

                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Length"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: String(presetConfigFor("P0PresetMainline").length)
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetMainline", "length", parsePresetInteger(text, presetConfigFor("P0PresetMainline").length, 160))
                                                    }
                                                }

                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Route Tag"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: presetConfigFor("P0PresetMainline").routeTag
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetMainline", "routeTag", text)
                                                    }
                                                }
                                            }
                                        }

                                        ColumnLayout {
                                            visible: selectedLibraryKind === "P0PresetCrusher" || selectedLibraryKind === "P0PresetFeederTransfer" || selectedLibraryKind === "P0PresetRouteAnnotation"
                                            Layout.fillWidth: true
                                            spacing: 4

                                            Label { text: "Title"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor(selectedLibraryKind).title || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig(selectedLibraryKind, "title", text)
                                            }

                                            Label { text: "Note"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                            TextField {
                                                Layout.fillWidth: true
                                                text: presetConfigFor(selectedLibraryKind).note || ""
                                                color: ink
                                                background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                onEditingFinished: updatePresetConfig(selectedLibraryKind, "note", text)
                                            }
                                        }

                                        ColumnLayout {
                                            visible: selectedLibraryKind === "P0PresetDualSilo"
                                            Layout.fillWidth: true
                                            spacing: 4

                                            RowLayout {
                                                Layout.fillWidth: true
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Left Silo"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: presetConfigFor("P0PresetDualSilo").leftLabel
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetDualSilo", "leftLabel", text)
                                                    }
                                                }
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Right Silo"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: presetConfigFor("P0PresetDualSilo").rightLabel
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetDualSilo", "rightLabel", text)
                                                    }
                                                }
                                            }

                                            RowLayout {
                                                Layout.fillWidth: true
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Route A"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: presetConfigFor("P0PresetDualSilo").routeAText
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetDualSilo", "routeAText", text)
                                                    }
                                                }
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Label { text: "Route B"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        text: presetConfigFor("P0PresetDualSilo").routeBText
                                                        color: ink
                                                        background: Rectangle { radius: 10; color: panel; border.width: 1; border.color: border }
                                                        onEditingFinished: updatePresetConfig("P0PresetDualSilo", "routeBText", text)
                                                    }
                                                }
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

                                            delegate: Item {
                                                required property int index
                                                readonly property bool showHeader: index === 0 || libraryModel.get(index - 1).category !== category
                                                required property string kind
                                                required property string label
                                                required property string category
                                                required property color fill
                                                required property string detail
                                                required property string sourceType
                                                required property string assetFile
                                                Layout.fillWidth: true
                                                implicitHeight: showHeader ? 86 : 64

                                                Column {
                                                    anchors.fill: parent
                                                    spacing: 6

                                                    Text {
                                                        visible: showHeader
                                                        text: category
                                                        color: accent
                                                        font.pixelSize: 10
                                                        font.bold: true
                                                        font.family: monoFont
                                                    }

                                                    Rectangle {
                                                        width: parent.width
                                                        height: 64
                                                        radius: 12
                                                        color: selectedLibraryKind === kind && selectedLibraryLabel === label ? Qt.darker(accentSoft, 1.02) : (libraryMouse.containsMouse ? Qt.lighter(panelSoft, 1.05) : panelAlt)
                                                        border.width: 1
                                                        border.color: selectedLibraryKind === kind && selectedLibraryLabel === label ? accent : (libraryMouse.containsMouse ? highlight : border)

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
                                                            Text { text: selectedLibraryKind === kind && selectedLibraryLabel === label ? "Focused for insertion" : "Select row, then Insert"; color: selectedLibraryKind === kind && selectedLibraryLabel === label ? accent : mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                                        }

                                                        CanvasButton {
                                                            id: quickInsert
                                                            anchors.right: parent.right
                                                            anchors.rightMargin: 10
                                                            anchors.verticalCenter: parent.verticalCenter
                                                            text: "Insert"
                                                            implicitWidth: 64
                                                            onClicked: {
                                                                designerWindow.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                                                designerWindow.insertSelectedLibraryItem()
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
                                                            onClicked: designerWindow.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                                            onDoubleClicked: {
                                                                designerWindow.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                                                designerWindow.insertSelectedLibraryItem()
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
                            Layout.fillHeight: true

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 8

                                Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 74
                                    radius: 10
                                    color: panelAlt
                                    border.width: 1
                                    border.color: border

                                    Column {
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 4
                                        Text { text: "Asset Browser"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                        Text { text: assetModel.count + " runtime SVG assets indexed for industrial pages"; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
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
                                            model: assetModel

                                            delegate: Rectangle {
                                                required property int index
                                                required property string category
                                                required property string name
                                                required property string file
                                                required property color fill
                                                required property string detail
                                                Layout.fillWidth: true
                                                implicitHeight: 68
                                                radius: 10
                                                color: selectedAssetIndex === index ? Qt.darker(accentSoft, 1.03) : panelAlt
                                                border.width: 1
                                                border.color: selectedAssetIndex === index ? accent : border

                                                RowLayout {
                                                    anchors.fill: parent
                                                    anchors.margins: 10
                                                    spacing: 10

                                                    Rectangle {
                                                        Layout.preferredWidth: 42
                                                        Layout.preferredHeight: 42
                                                        radius: 10
                                                        color: panel
                                                        border.width: 1
                                                        border.color: border

                                                        Image {
                                                            anchors.centerIn: parent
                                                            width: 22
                                                            height: 22
                                                            fillMode: Image.PreserveAspectFit
                                                            source: assetUrl(file)
                                                        }
                                                    }

                                                    ColumnLayout {
                                                        Layout.fillWidth: true
                                                        spacing: 2
                                                        Text { text: name; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                                        Text { text: category; color: accent; font.pixelSize: 10; font.family: bodyFont }
                                                        Text { text: detail; color: mutedInk; font.pixelSize: 10; font.family: bodyFont; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                                                    }

                                                    CanvasButton {
                                                        text: "Insert"
                                                        implicitWidth: 64
                                                        onClicked: {
                                                            selectedAssetIndex = index
                                                            designerWindow.selectLibraryEntry("AssetIcon", name, fill, category, detail, "asset", file)
                                                            designerWindow.insertSelectedLibraryItem()
                                                        }
                                                    }
                                                }

                                                MouseArea {
                                                    anchors.fill: parent
                                                    acceptedButtons: Qt.LeftButton
                                                    onClicked: {
                                                        selectedAssetIndex = index
                                                        designerWindow.selectLibraryEntry("AssetIcon", name, fill, category, detail, "asset", file)
                                                    }
                                                }
                                            }
                                        }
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
                                        Text { text: "Project Tags"; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                        Text { text: projectTags.length + " tags remain available for runtime and future editors. PR-K keeps them frozen."; color: mutedInk; font.pixelSize: 10; font.family: bodyFont; wrapMode: Text.WordWrap; width: parent.width }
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
                                        Text { text: pages[currentPageIndex].title + "  |  " + templateLabel(pages[currentPageIndex].templateType || "overview") + "  |  " + layerModel.count + " objects"; color: mutedInk; font.pixelSize: 11; font.family: bodyFont }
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
                                    Text { text: "Runtime Alignment"; color: ink; font.pixelSize: 13; font.bold: true; font.family: headingFont }
                                    Text { text: "Current page maps to " + currentPageTemplateLabel + ". Runtime currently supports overview, overview P0, process P0, process, detail, video, and video P0 template families."; color: mutedInk; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 11; font.family: bodyFont }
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
                                required property string templateName
                                implicitWidth: Math.max(100, pageTabLabel.implicitWidth + 30)
                                implicitHeight: 30
                                radius: 8
                                color: index === designerWindow.currentPageIndex ? panelSoft : "transparent"
                                border.width: 1
                                border.color: index === designerWindow.currentPageIndex ? highlight : "transparent"

                                Text {
                                    id: pageTabLabel
                                    anchors.centerIn: parent
                                    text: pageName + "  [" + templateName + "]"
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
                        Label { text: currentPageTemplateLabel; color: accent; font.pixelSize: 10; font.family: monoFont }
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

                        Rectangle {
                            anchors.fill: parent
                            color: currentPageBackgroundColor
                            border.width: 1
                            border.color: canvasFrame
                        }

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
                            text: layerModel.count === 0 ? ("Canvas ready. Start with " + currentPageTemplateLabel + " blocks, process glyphs, or industrial assets.") : ""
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
                        implicitHeight: 232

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

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 58
                                radius: 10
                                color: panel
                                border.width: 1
                                border.color: border

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 2
                                    Text { text: "Page Template"; color: mutedInk; font.pixelSize: 10; font.family: bodyFont }
                                    Text { text: currentPageTemplateLabel; color: ink; font.pixelSize: 12; font.bold: true; font.family: headingFont }
                                    Text { text: "Library and asset browser now group entries around this page family."; color: accent; font.pixelSize: 10; font.family: bodyFont }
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
                        implicitHeight: 468

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Label {
                                text: selectedComponentMetadata.designerGroup ? ("Selection  |  " + selectedComponentMetadata.designerGroup) : "Selection"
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

                            Label {
                                text: selectedComponentMetadata.title
                                      ? (selectedComponentMetadata.title + "  |  " + selectedComponentMetadata.category)
                                      : (selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.assetSource ? "Asset-backed node" : (selectedItem ? "Template / component node" : "Select a node to inspect"))
                                color: accent
                                font.pixelSize: 10
                                font.family: bodyFont
                            }

                            Label {
                                visible: selectedEditableMetadataFields.length > 0
                                text: "元数据字段"
                                color: ink
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFont
                            }

                            Repeater {
                                model: selectedEditableMetadataFields

                                delegate: ColumnLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: 26
                                        radius: 8
                                        color: panel
                                        border.width: 1
                                        border.color: border
                                        visible: index === 0 || selectedEditableMetadataFields[index - 1].group !== modelData.group

                                        Label {
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.left: parent.left
                                            anchors.leftMargin: 10
                                            text: modelData.groupTitle
                                            color: accent
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: headingFont
                                        }
                                    }

                                    Label {
                                        text: metadataDisplayLabel(modelData.name)
                                        color: mutedInk
                                        font.pixelSize: 10
                                        font.family: bodyFont
                                    }

                                    StyledComboBox {
                                        Layout.fillWidth: true
                                        visible: String(modelData.fieldType).indexOf("choice:") === 0
                                        enabled: selectedItem !== null
                                        model: metadataFieldChoices(modelData.fieldType)
                                        currentIndex: Math.max(0, metadataFieldChoices(modelData.fieldType).indexOf(String(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : ""))))
                                        onActivated: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, currentText, modelData.defaultValue)
                                    }

                                    TextField {
                                        Layout.fillWidth: true
                                        visible: modelData.fieldType !== "bool" && modelData.fieldType !== "array" && String(modelData.fieldType).indexOf("choice:") !== 0
                                        enabled: selectedItem !== null
                                        text: String(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : ""))
                                        color: ink
                                        selectedTextColor: "#08111b"
                                        selectionColor: highlight
                                        background: Rectangle {
                                            radius: 10
                                            color: panel
                                            border.width: 1
                                            border.color: border
                                        }
                                        onEditingFinished: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, text, modelData.defaultValue)
                                    }

                                    TextArea {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 72
                                        visible: modelData.fieldType === "array"
                                        enabled: selectedItem !== null
                                        text: JSON.stringify(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : []))
                                        color: ink
                                        wrapMode: TextEdit.Wrap
                                        selectByMouse: true
                                        background: Rectangle {
                                            radius: 10
                                            color: panel
                                            border.width: 1
                                            border.color: border
                                        }
                                        onActiveFocusChanged: if (!activeFocus) { updateSelectedMetadataProperty(modelData.name, modelData.fieldType, text, modelData.defaultValue) }
                                    }

                                    CheckBox {
                                        visible: modelData.fieldType === "bool"
                                        enabled: selectedItem !== null
                                        checked: Boolean(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : false))
                                        text: metadataDisplayLabel(modelData.name)
                                        onToggled: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, checked, modelData.defaultValue)
                                    }
                                }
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

                    DesignerComponents.DesignerBindingsActionsPanel {
                        visible: rightPanelVisible
                        selectedComponentMetadata: designerWindow.selectedComponentMetadata
                        selectedItem: designerWindow.selectedItem
                        bindingPropertyOptions: designerWindow.inspectorBindingPropertyOptions
                        bindingProperty: designerWindow.inspectorBindingProperty
                        bindingTag: designerWindow.inspectorBindingTag
                        actionTriggerOptions: designerWindow.inspectorActionTriggerOptions
                        actionTrigger: designerWindow.inspectorActionTrigger
                        actionType: designerWindow.inspectorActionType
                        actionTarget: designerWindow.inspectorActionTarget
                        actionProperty: designerWindow.inspectorActionProperty
                        actionValue: designerWindow.inspectorActionValue
                        panelColor: designerWindow.panel
                        panelAltColor: designerWindow.panelAlt
                        borderColor: designerWindow.border
                        inkColor: designerWindow.ink
                        mutedInkColor: designerWindow.mutedInk
                        accentColor: designerWindow.accent
                        headingFontFamily: designerWindow.headingFont
                        bodyFontFamily: designerWindow.bodyFont
                        onBindingPropertyChangedByUser: function(propertyName) { designerWindow.setInspectorBindingProperty(propertyName) }
                        onBindingTagChangedByUser: function(tagName) { designerWindow.inspectorBindingTag = tagName }
                        onApplyBindingRequested: designerWindow.applyInspectorBinding()
                        onRemoveBindingRequested: function(propertyName) { designerWindow.removeInspectorBinding(propertyName) }
                        onClearBindingEditorRequested: designerWindow.clearInspectorBindingEditor()
                        onActionTriggerChangedByUser: function(triggerName) { designerWindow.setInspectorActionTrigger(triggerName) }
                        onActionTypeChangedByUser: function(actionType) { designerWindow.inspectorActionType = actionType }
                        onActionTargetChangedByUser: function(targetId) { designerWindow.inspectorActionTarget = targetId }
                        onActionPropertyChangedByUser: function(propertyName) { designerWindow.inspectorActionProperty = propertyName }
                        onActionValueChangedByUser: function(valueText) { designerWindow.inspectorActionValue = valueText }
                        onApplyActionRequested: designerWindow.applyInspectorAction()
                        onRemoveActionRequested: function(triggerName) { designerWindow.removeInspectorAction(triggerName) }
                        onClearActionEditorRequested: designerWindow.clearInspectorActionEditor()
                    }
                }
            }
        }
    }

}
