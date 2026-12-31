pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components" as DesignerComponents
import "../../../common/qml/theme" as SharedTokens
import "../app/CanvasGeometry.js" as Geometry
import "../app/DesignerCatalogs.js" as Catalogs
import "qrc:/apps/common/qml/components/presentation/HyModernPresentation.js" as ModernPresentation

Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root
    // 画布默认持有键盘焦点；检查器输入框获焦时自动让出（QML 焦点链）。
    focus: true

    // #1177 可审核候选：画布与外壳统一使用已冻结的浅色 DesignSystem（HyTokens），
    // 不再用 HSDT 的近黑 pageSurface* 令牌造成「白壳 + 黑画布」割裂。

    // #1177 U3：真实落盘到 .hy。画布几何/属性经 projectDocumentController.saveProject/
    // loadProject 写入/读回 canonical 工程文件（presentation.pages[].items），
    // 实现"保存 → 完整关闭 → 重新打开 → 几何/属性仍在"。路径由控制器按 projectId 解析。
    property string projectId: ""
    property string projectName: ""
    readonly property string canvasProjectPath: (projectId && projectId.length > 0 && projectDocumentController)
        ? projectDocumentController.projectFilePath(projectId)
        : ""

    // #1177 P0-B：当前工程被打开/加载时对应的真实源文件路径（外部打开时为被打开路径，
    // 保存到 AppData 后由 Shell 切换为 projectFilePath）。loadCanvasLayout 优先从此路径读取，
    // 避免「从 examples/ 打开 canonical 却回退到 AppData 稳定路径导致画布加载失败」。
    property string projectSourcePath: ""

    readonly property alias canvasViewportItem: canvasViewport
    readonly property alias canvasDropZoneItem: canvasDropZone
    readonly property alias canvasItemsLayerItem: canvasItemsLayer

    property bool hasProject: true
    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property int currentPageIndex: 0
    property var selectedItem: null
    property string selectedItemNodeLabel: selectedItem && selectedItem.nodeLabel ? selectedItem.nodeLabel : ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    // 集成工作台已有资源/资产树；默认把中心留给画布。需要时显式打开同一真实构件库。
    property bool embeddedWorkbenchRenderer: false
    property bool toolboxOpen: !root.shellRoot
    readonly property bool toolboxCanDock: root.hasProject && root.width >= 620
    readonly property bool toolboxVisible: root.toolboxCanDock && root.toolboxOpen
    property var armedAsset: null
    readonly property var toolboxComponents: {
        if (root.shellRoot) root.shellRoot.userCatalogVersion
        const ctrl = typeof projectDocumentController !== "undefined" ? projectDocumentController : null
        const built = ctrl && ctrl.assetCatalog ? (ctrl.assetCatalog().components || []) : []
        const user = ctrl && ctrl.userComponentCatalog ? (ctrl.userComponentCatalog().components || []) : []
        return built.concat(user)
    }
    readonly property var toolboxKits: {
        const ctrl = typeof projectDocumentController !== "undefined" ? projectDocumentController : null
        return ctrl && ctrl.assetCatalog ? (ctrl.assetCatalog().kits || []) : []
    }
    function armAsset(info) {
        if (!root.hasProject || !root.pageModel || !root.pageModel.length) {
            root.showStatus("请先新建或打开画面")
            return
        }
        root.armedAsset = info
        root.currentTool = "select"
        root.forceActiveFocus()
        root.showStatus("点击画布放置 " + (info.displayName || info.kitName || "组件") + "，Esc 取消")
    }
    function placeArmedAsset(x, y) {
        const info = root.armedAsset
        if (!info) return false
        const ok = root.insertCanvasComponent(info, Math.round(x), Math.round(y))
        if (ok) root.armedAsset = null
        return ok
    }
    function insertAtCenter(info) {
        root.armedAsset = null
        const size = info.defaultSize || { width: 200, height: 110 }
        return root.insertCanvasComponent(info,
            Math.max(0, Math.round((canvasDropZone.width - size.width) / 2)),
            Math.max(0, Math.round((canvasDropZone.height - size.height) / 2)))
    }
    onProjectIdChanged: root.armedAsset = null
    onCurrentPageIndexChanged: root.armedAsset = null
    property bool bottomPanelVisible: false
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "输出"
    property string bottomPanelText: ""
    property int canvasZoom: 100
    // 适应模式：视口变化时重新适应；任何手动缩放/平移都退出该模式。
    property bool fitMode: true
    property int canvasRulerSize: 22
    property real canvasPanX: 0
    property real canvasPanY: 0
    property int currentPageWidth: 1920
    property int currentPageHeight: 1080
    // Engineering page appearance is document evidence, not desktop chrome.
    // The legacy fallback uses the same authored raw palette as the assets.
    property color currentPageBackgroundColor: {
        const page = (root._loadedPages || [])[root.currentPageIndex] || ({})
        const bg = page.background
        return bg && typeof bg.color === "string" && bg.color.length > 0
                ? bg.color : HyTokens.authoredColor("surfaceCanvas")
    }
    property color canvasTone: HyTokens.surfaceCanvas
    property color canvasGrid: HyTokens.borderSubtle
    property color canvasFrame: HyTokens.borderStrong
    property color panel: HyTokens.surfacePanel
    property color panelColor: panel
    property color panelAlt: HyTokens.surfacePanelAlt
    property color panelAltColor: panelAlt
    property color panelSoftColor: panelAlt
    property color border: HyTokens.borderSubtle
    property color borderColor: border
    property color ink: HyTokens.textPrimary
    property color inkColor: ink
    property color mutedInk: HyTokens.textSecondary
    property color mutedInkColor: mutedInk
    property color accent: HyTokens.brandPrimary
    property color accentColor: accent
    property color highlightColor: accent
    property string headingFont: "Segoe UI"
    property string headingFontFamily: headingFont
    property string bodyFont: "Segoe UI"
    property string bodyFontFamily: bodyFont
    property string monoFont: "Cascadia Mono"
    property string monoFontFamily: monoFont
    // #1177 闭环：画面页签(屏幕)默认空；载入工程后由 loadCanvasLayout 从 .hy 的
    // presentation.pages 真实填充，绝不使用硬编码演示页。
    property var pageModel: []
    // #1177 P0-B/#3：最近一次 load 得到的真实工程页面数组（按工程真实 page.id 索引），
    // 供切换页面、保存时按真实 id 定位，避免把编辑器页 canvas 与用户工程画面 id 混淆。
    property var _loadedPages: []
    property var layerModel: []
    property int layerCount: Array.isArray(layerModel) ? layerModel.length : ((layerModel && layerModel.count !== undefined) ? layerModel.count : 0)
    property var canvasItemsLayer: null
    property string selectedObjectSummary: ""

    // 原型自给：壳内无宿主控制器时，画布控件（增删/选择/移动/层级/缩放）直接操作
    // 本地 widget 模型；宿主存在时不受影响（宿主会接管 selectedItem 与这些信号）。
    property var canvasWidgets: []
    // 锁定版本资产解析失败时保留可定位原因，不用内置回退冒充原版。
    property string lastAssetResolutionError: ""
    // 按 widgetId 记录可定位的资产解析问题，避免单字符串覆盖多图元故障。
    property var assetResolutionDiagnostics: []
    // 撤销/重做（快照栈）：覆盖画布本地变更（增删/移动/尺寸/属性/颜色/绑定/z 序/再制）。
    // 载入与权威重投影不入栈（由 _resetUndo 清理），避免「撤销把载入也撤掉」。
    property var _undoStack: []
    property var _redoStack: []
    readonly property bool canUndo: _undoStack.length > 0
    readonly property bool canRedo: _redoStack.length > 0
    property bool _initialFitDone: false
    // 8 点缩放手柄：归一化锚点（0/0.5/1）与对应光标形状。
    readonly property var _handleNX: [0, 0.5, 1, 1, 1, 0.5, 0, 0]
    readonly property var _handleNY: [0, 0, 0, 0.5, 1, 1, 1, 0.5]
    readonly property var _handleCursors: [
        Qt.SizeFDiagCursor, Qt.SizeVerCursor, Qt.SizeBDiagCursor, Qt.SizeHorCursor,
        Qt.SizeFDiagCursor, Qt.SizeVerCursor, Qt.SizeBDiagCursor, Qt.SizeHorCursor
    ]
    // 画布本地增删/拖拽/缩放的任何结果都立即同步给 Controller 权威，
    // 使"权威重投影"永远基于最新数据（避免旧权威覆盖刚落件的图元）。
    onCanvasWidgetsChanged: {
        if (!root._syncingFromController) root.syncCanvasToController()
    }
    property int selectedWidgetIndex: -1
    // #1177 GUI 打磨：画布多选 + 批量删除实例（选择集 + 多选模式开关）。
    property bool multiSelect: false
    property var selectedWidgetIds: []
    // #1177 版本化模板：壳引用，用于把实例快照发布到壳（供 modelInstances 跨页阅读）与接收升级指令。
    property var shellRoot: null
    property var lastCanvasWidgets: []
    readonly property var selectedWidget: (selectedWidgetIndex >= 0 && selectedWidgetIndex < canvasWidgets.length) ? canvasWidgets[selectedWidgetIndex] : null
    // Editor-only reading context. These values never enter the project
    // document, asset metadata or Runtime rendering.
    readonly property var readingWidget: root.multiSelect ? null : root.selectedWidget
    readonly property var readingCard: {
        if (!root.readingWidget || root.selectedWidgetIndex < 0 || !widgetRepeater.count) return null
        return widgetRepeater.itemAt(root.selectedWidgetIndex)
    }
    function widgetTypeLabel(w) {
        const t = String((w && (w.componentType || w.type)) || "")
        switch (t) {
        case "IndustrialPump": return "工业泵"
        case "IndustrialMetricCard": return "指标卡"
        case "IndustrialStatusLight": return "状态指示灯"
        case "IndustrialMetricReadout": return "工业指标读数"
        case "IndustrialStateBadge": return "工业状态徽标"
        case "IndustrialLabeledValue": return "标签数值"
        case "IndustrialTank": return "储罐"
        case "IndustrialValve": return "阀门"
        case "IndustrialPipe": return "管道"
        default: return t || "图元"
        }
    }
    function readingWidgetTitle(w) {
        return String((w && (w.displayLabel || w.label)) || "未命名图元") + " · " + root.widgetTypeLabel(w)
    }
    function readingBindingText(w) {
        const page = (root._loadedPages || [])[root.currentPageIndex] || {}
        if (w && root.shellRoot && typeof root.shellRoot.canvasBindingReading === "function")
            return root.shellRoot.canvasBindingReading(String(w.id || ""), String(page.id || ""))
        const rows = w ? root.previewBindingModels(w) : []
        if (!rows.length) return "未绑定点位"
        const source = String((rows[0] || {}).sourceRef || "")
        return "点位绑定 " + rows.length + " 项" + (source ? " · " + source : "")
    }

    // 参与批量操作的图元数量：始终由统一选择集_selectedIndexes()派生，避免旧路径残留 id。
    readonly property int selectionCount: root._selectedIndexes().length
    // #1177 U2：跨页共享编辑对象身份。objectBindings（来自 Shell）以 objectId 为键存 Tag 绑定；
    // selectedObjectId（来自 Shell）反映当前选中对象的稳定身份，供 tags/15 绑定到同一身份。
    property var objectBindings: ({})
    property string selectedObjectId: ""
    // #1177 模型创作 UI 打磨：来自 modelDefinition（按类型）/ modelInstances（按实例）的跳转高亮。
    property string highlightedComponentType: ""
    property string highlightedWidgetId: ""
    // #1177 U4：隔离模拟预览开关与 mock 数据源（来自 Shell）。开启时画布值由纯函数 mock 驱动，
    // 不依赖真实 Tag/RTDB，清晰标注为 Prototype/Mock 边界。
    property bool simulationPreviewEnabled: false
    property var simulateValue: null
    property int _insertTypeCursor: 0
    // #1177 组态编辑：画布把本地增删/拖拽结果提交给 Controller 时抑制自身重建，避免打断交互。
    property bool _syncingFromController: false
    readonly property var _widgetTypes: [
        { type: "Button", label: "按钮", color: tokens.pageAccentPrimary },
        { type: "Text", label: "文本", color: tokens.pageSurfaceRaised },
        { type: "Indicator", label: "指示灯", color: tokens.pageSuccess },
        { type: "Gauge", label: "仪表", color: tokens.pageSurfacePanelRaised }
    ]

    signal insertRequested()
    // Ctrl+S：交给壳执行「保存当前页」命令（画布不直接落盘，保持命令归属清晰）。
    signal saveRequested()

    // #1177 组态编辑：Controller 是当前编辑文档的唯一权威；canvasWidgets 只是其投影。
    // 检查器/Binding 的每次增量编辑都会触发本信号，画布据此重投影（组件预览立即反映）。
    Connections {
        target: projectDocumentController
        // 仅在真实 C++ 权威（暴露编辑会话）下启用；测试替身/旧宿主不订阅不存在的信号。
        enabled: (projectDocumentController && projectDocumentController.hasEditingSession !== undefined)
        function onEditingDocumentChanged() {
            if (!root._syncingFromController) {
                root.cancelGroupDrag()
                root.reloadFromEditingDocument()
            }
        }
    }
    // 从 Controller/工程文档重投影画布时必须抑制回写：载入、切页、空页都不是用户编辑。
    function setCanvasWidgetsSilently(next) {
        root._syncingFromController = true
        try { root.canvasWidgets = next } finally { root._syncingFromController = false }
    }
    // 画布本地增删/拖拽结果在检查器编辑前提交给 Controller，避免属性编辑覆盖未提交的几何变更。
    // 提交期间抑制投影重建（syncEditingPageItems 会发信号），不打断当前交互。
    function syncCanvasToController() {
        if (root.shellRoot && typeof root.shellRoot.denyLegacyModernWrite === "function" && root.shellRoot.denyLegacyModernWrite(null)) return false
        if (!projectDocumentController || !projectDocumentController.hasEditingSession
                || typeof projectDocumentController.syncEditingPageItems !== "function") return false
        if (root.shellRoot && typeof root.shellRoot.ambiguousBindingOverlayId === "function"
                && root.shellRoot.ambiguousBindingOverlayId()) {
            root.showStatus("跨画面重复图元身份存在未定位的绑定编辑，拒绝提交画布")
            return false
        }
        const curIdx = (root.currentPageIndex >= 0 && root.currentPageIndex < root._loadedPages.length)
            ? root.currentPageIndex : 0
        const pg = root._loadedPages[curIdx] || ({})
        const pageId = pg.id || (root.pageModel[curIdx] ? root.pageModel[curIdx].templateName : "") || ""
        // 携带投影所基于的修订号：期间若 Controller 已被属性/Binding 编辑推进，
        // 该陈旧投影会被拒绝，避免整页数据反向覆盖并发增量。
        const rev = (typeof projectDocumentController.editingRevision === "number")
            ? projectDocumentController.editingRevision : -1
        root._syncingFromController = true
        let ok = false
        try {
            ok = projectDocumentController.syncEditingPageItems(
                String(pageId), buildItemsFromCanvas(), rev)
        } finally {
            root._syncingFromController = false
        }
        return ok
    }
    // A user deletion that empties the page must be explicit. Never grant
    // empty-page permission to generic load/reprojection events.
    function reloadFromEditingDocument() {
        if (!projectDocumentController || !projectDocumentController.hasEditingSession) return
        const doc = projectDocumentController.editingDocument
        const pagesRes = readList((doc && doc.project) ? doc.project.pages : [], "pages")
        if (!pagesRes.valid || pagesRes.value.length === 0) return
        const pages = pagesRes.value
        const idx = (root.currentPageIndex >= 0 && root.currentPageIndex < pages.length) ? root.currentPageIndex : 0
        const itemsRes = readList((pages[idx] || {}).items, "items")
        if (!itemsRes.valid) return
        const prevId = (root.selectedWidgetIndex >= 0 && root.canvasWidgets[root.selectedWidgetIndex])
            ? String(root.canvasWidgets[root.selectedWidgetIndex].id || "") : ""
        root._syncingFromController = true
        try {
            root.canvasWidgets = mapItems(itemsRes.value)
        } finally {
            root._syncingFromController = false
        }
        let restored = -1
        if (prevId.length > 0) {
            for (let i = 0; i < root.canvasWidgets.length; ++i) {
                if (String(root.canvasWidgets[i].id || "") === prevId) { restored = i; break }
            }
        }
        root.setWidgetSelection(restored >= 0 ? [root.canvasWidgets[restored].id] : [], false)
    }
    signal toggleToolRequested()
    signal fitCanvasRequested()
    signal resetCanvasRequested()
    signal toggleBottomPanelRequested()
    signal zoomOutRequested()
    signal zoomInRequested()
    signal bringToFrontRequested()
    signal sendToBackRequested()
    signal duplicateRequested()
    signal deleteRequested()
    signal switchPage(int index)
    signal selectCanvasItem(var item, string message)
    signal widgetComponentDropped(var widgetInfo, int dropX, int dropY)
    // #1177 U2：选中对象身份变化时上报（tags/15 据此绑定到同一 objectId）。
    signal objectIdentitySelected(string objectId, var bindableProperties, string label)
    // 图元绑定徽标被点击：请壳选中该对象并切到绑定检查器。
    signal bindingBadgeClicked(string widgetId)

    // One result-bearing insertion boundary for drag/drop and picker.
    // The public signal is kept for existing integrations, but its void
    // return must never be used to mark a failed drop as successful.
    function insertCanvasComponent(widgetInfo, dropX, dropY) {
        if (!root.hasProject) {
            root.showStatus("请先打开或新建工程，再插入组件")
            return false
        }
        if (!root.pageModel || root.currentPageIndex < 0 || root.currentPageIndex >= root.pageModel.length) {
            root.showStatus("请先新建或打开画面，再插入组件")
            return false
        }
        if (!widgetInfo || typeof widgetInfo !== "object") {
            root.showStatus("无法插入：组件信息无效")
            return false
        }
        if (widgetInfo.fromAssetKit)
            return root.addCanvasKit(widgetInfo, dropX, dropY)
        if (!widgetInfo.type || typeof widgetInfo.type !== "string") {
            root.showStatus("无法插入：组件类型缺失")
            return false
        }
        const label = widgetInfo.label || widgetInfo.displayName || "组件"
        return root.addCanvasWidget(label, dropX, dropY, "", widgetInfo)
    }

    onWidgetComponentDropped: function(widgetInfo, dropX, dropY) {
        root.insertCanvasComponent(widgetInfo, dropX, dropY)
    }

    // #1177 模型创作 UI 打磨：判断某画布实例是否命中 modelDefinition（按类型）/ modelInstances（按 id）的跳转高亮。
    // #1177 GUI 打磨：额外命中壳级 selectedComponentType（modelBrowser/modelDefinition 选中类型、modelInstances 点击实例），实现类型→实例实时联动。
    function isWidgetHighlighted(w) {
        if (!w) return false
        if (root.highlightedWidgetId && w.id === root.highlightedWidgetId) return true
        if (root.highlightedComponentType && (w.componentType || "") === root.highlightedComponentType) return true
        if (root.shellRoot && root.shellRoot.selectedComponentType && (w.componentType || w.assetId || "") === root.shellRoot.selectedComponentType) return true
        return false
    }

    // #1177 版本化模板：实例来源类型版本是否落后于类型当前版本（内置资产目录 + 本工程用户类型均纳入）。
    function componentVersionDecision(w) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController)
            return { state: "blocked", definition: null }
        const a = (projectDocumentController.assetCatalog && projectDocumentController.assetCatalog()) || {}
        const u = (projectDocumentController.userComponentCatalog && projectDocumentController.userComponentCatalog()) || {}
        return Catalogs.resolveComponentVersion(w, a.components, u.components)
    }
    function isWidgetDrifted(w) {
        return root.componentVersionDecision(w).state === "upgrade"
    }
    // C06/R3 数据保护：完整版本迁移尚未证明，任何用户工程事实都不能被类型默认覆盖。
    // 分别检查 Controller 权威 item、canvas 有效/unknown 投影、Shell overlay 三处，
    // 任一处出现正式/兼容绑定、成员引用、冻结或异常表示即拒绝；缺权威同样拒绝。
    // 不再拿待升级目标类型的默认值做"纯继承"比对，避免把继承默认误判为可安全升级。
    function upgradeBlockReason(w) {
        if (!w || !w.id) return "图元身份缺失，工程未修改"
        // 严格空形态：只有 undefined / 空数组（simple 另允许兼容空 map）才算无用户事实。
        // string/number/null/非空对象一律是异常表示，不能当作"空"。
        const strictEmpty = function (value, allowEmptyMap) {
            if (value === undefined) return true
            if (Array.isArray(value)) return value.length === 0
            if (allowEmptyMap && value && typeof value === "object" && !Array.isArray(value))
                return Object.keys(value).length === 0
            return false
        }
        const deny = "当前实例存在无法证明保真的工程事实，暂不支持自动版本升级，工程未修改"
        if (typeof projectDocumentController === "undefined" || !projectDocumentController
                || typeof projectDocumentController.editingItem !== "function")
            return "工程权威不可用，暂不支持自动版本升级，工程未修改"
        const ctrl = projectDocumentController
        const doc = ctrl.editingDocument || {}
        const pages = ((doc.project || {}).pages) || []
        // 1) 当前页与工程级唯一身份：只接受当前活动页中恰好一个同 id 图元。
        const page = (root._loadedPages || [])[root.currentPageIndex] || {}
        const pageId = String(page.id || "")
        let authorityMatches = 0
        for (let i = 0; i < pages.length; ++i) {
            const pg = pages[i]
            const items = (pg && pg.items) || []
            for (let j = 0; j < items.length; ++j)
                if (items[j] && String(items[j].id || "") === String(w.id)) ++authorityMatches
        }
        if (!pageId || authorityMatches !== 1)
            return "当前页或工程中图元身份不唯一，暂不支持自动版本升级，工程未修改"
        const authoritative = ctrl.editingItem(String(w.id))
        if (!authoritative || String(authoritative.id || "") !== String(w.id))
            return "图元在工程权威中不存在，暂不支持自动版本升级，工程未修改"
        // 2) Controller 权威：正式绑定/成员/兼容绑定/冻结/异常表示均需严格空。
        if (authoritative.inherit === false) return deny
        if (!strictEmpty(authoritative.bindingModels, false)
                || !strictEmpty(authoritative.bindings, true)
                || !strictEmpty(authoritative.memberPresentationRefs, false)) return deny
        // 载入基线投影非空或异常（含字符串/null）说明已有用户编辑历史，拒绝。
        if (!strictEmpty(authoritative.loadedBindingModels, false)
                || !strictEmpty(authoritative.loadedBoundTps, false)
                || !strictEmpty(authoritative._loadedBoundTps, false)) return deny
        // 3) canvas 有效/unknown 投影：同样严格空形态。
        if (w.inherit === false
                || !strictEmpty(w.bindingModels, false)
                || !strictEmpty(w.bindings, true)
                || !strictEmpty(w.memberPresentationRefs, false)
                || !strictEmpty(w.loadedBindingModels, false)
                || !strictEmpty(w.loadedBoundTps, false)
                // unknown 是 canvas mapItems 的归一化兜底容器，空对象属正常无事实；
                // 非空对象（含成员引用/兼容绑定等）才拒绝。
                || !strictEmpty(w.unknown, true)) return deny
        // 4) Shell overlay 不可用时不能证明无未保存编辑：拒绝。
        const shell = root.shellRoot
        if (!shell || !shell.objectBindings
                || Object.prototype.hasOwnProperty.call(shell.objectBindings, String(w.id)))
            return "存在未保存绑定修改或编辑投影不可用，暂不支持自动版本升级，工程未修改"
        return ""
    }

    // #1177 版本化模板：把某实例的继承重置为当前类型默认（升级到最新版本）并记 sourceVersion。
    // 支持资产（内置目录）与本工程用户类型；widgetId="__ALL__" 时批量升级所有漂移实例。
    function upgradeWidgetToCurrentType(widgetId) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        const arr = canvasWidgets.slice()
        let blockedReason = ""
        if (widgetId === "__ALL__") {
            // R9 默认整体提交：先对全部漂移实例预检，任一受阻即零变更，
            // 不做未批准的隐式部分执行（显式分批是独立产品能力，本批次不实现）。
            for (let i = 0; i < arr.length; ++i) {
                if (!root.isWidgetDrifted(arr[i])) continue
                const reason = root.upgradeBlockReason(arr[i])
                if (reason) { blockedReason = reason; break }
            }
            if (blockedReason) {
                root.showStatus("批量升级已取消（工程未修改）：" + blockedReason)
                return
            }
            for (let i = 0; i < arr.length; ++i)
                if (root.isWidgetDrifted(arr[i])) arr[i] = root.upgradedWidget(arr[i])
        } else {
            for (let i = 0; i < arr.length; ++i) {
                if (arr[i].id !== widgetId) continue
                if (root.isWidgetDrifted(arr[i])) {
                    blockedReason = root.upgradeBlockReason(arr[i])
                    if (!blockedReason) arr[i] = root.upgradedWidget(arr[i])
                }
                break
            }
            if (blockedReason) {
                root.showStatus("升级已取消（工程未修改）：" + blockedReason)
                return
            }
        }
        if (!arr.some(function (w, i) { return w !== canvasWidgets[i] })) {
            root.showStatus("无唯一可升级的类型版本，工程未修改")
            return
        }
        if (!root.commitCanvasEdit(arr)) return
        root.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = arr
    }
    function upgradedWidget(w) {
        const decision = root.componentVersionDecision(w)
        if (decision.state !== "upgrade" || !decision.definition) return w
        const typeDef = decision.definition
        const eff = projectDocumentController.materializeComponentInstance(
            typeDef.defaultProperties || {}, typeDef.bindingModels || [], {}, [])
        const newBindings = (eff && eff.bindingModels && eff.bindingModels.length) ? eff.bindingModels
            : (typeDef.bindingModels || [])
        return Object.assign({}, w, {
            bindingModels: newBindings,
            // 显式升级建立新的继承基线：loadedBindingModels 必须同步到当前类型默认。
            // 否则 mergeBindingsForSave 仍以旧基线合并，新增 targetProperty 在即时保存中丢失，
            // 重开后又按类型默认物化出来，形成即时态/重开态不一致。
            loadedBindingModels: newBindings.slice(),
            sourceVersion: String(typeDef.version),
            assetSource: decision.source,
            inherit: true
        })
    }

    // #1177 版本化模板：冻结/解冻某实例（仅资产实例有意义）。冻结后重载保留快照、免类型变更覆盖；
    // 解冻后恢复继承（下次重载按当前目录重算）。冻结时以当前类型版本作钉定基准。
    function setWidgetPinned(widgetId, pinned) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        const arr = canvasWidgets.slice()
        for (let i = 0; i < arr.length; ++i) {
            if (arr[i].id === widgetId) {
                // 冻结只切换 inherit；不得顺手把 sourceVersion 改成当前定义版本，
                // 那会让冻结语义偷偷变成升级。版本变化只能由显式升级路径产生。
                const ver = arr[i].sourceVersion || ""
                arr[i] = Object.assign({}, arr[i], { inherit: !pinned, sourceVersion: ver })
                break
            }
        }
        if (!root.commitCanvasEdit(arr)) return
        root.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = arr
    }

    // ── 撤销/重做（HY-UX-DES-002「编辑支持撤销重做」）────────────────────────
    // 快照式实现：画布条目均为纯数据（字符串/数字/数组/对象），深拷贝可安全回放。
    function _resetUndo() {
        root.cancelGroupDrag()
        root._undoStack = []
        root._redoStack = []
    }
    // All ordinary user edits use the same canonical history as kit insertion.
    // No projection or history is advanced before the Controller accepts it.
    function commitCanvasEdit(next) {
        if (root.shellRoot && typeof root.shellRoot.denyLegacyModernWrite === "function" && root.shellRoot.denyLegacyModernWrite(null)) return false
        if (root.shellRoot && next.some(w => w && ModernPresentation.identity(w.type || w.componentType, w.assetId))) {
            root.showStatus("当前旧工作台仅查看；新图元编辑能力尚未开放"); return false
        }
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        if (!root.hasProject || !ctrl || !ctrl.hasEditingSession || !page.id
                || typeof ctrl.commitEditingCanvasItems !== "function") {
            root.showStatus("无法编辑画面：缺少有效工程会话")
            return false
        }
        const stack = root._undoStack.slice()
        const beforeBindings = root.kitBindingSnapshot()
        let receipt
        root._syncingFromController = true
        try {
            receipt = ctrl.commitEditingCanvasItems(String(page.id),
                root.projectItemsForWidgets(next), ctrl.editingRevision)
        } finally {
            root._syncingFromController = false
        }
        if (!receipt || !receipt.pageId) {
            root.showStatus("无法编辑画面：" + (ctrl.lastError || "工程修订已变化"))
            return false
        }
        root.setCanvasWidgetsSilently(next)
        if (receipt.beforeDigest === receipt.afterDigest) return true
        const afterBindings = root.kitBindingSnapshot()
        stack.push({ canvasReceipt: receipt, beforeBindings: beforeBindings, afterBindings: afterBindings })
        while (stack.length > 50) stack.shift()
        root._undoStack = stack
        root._redoStack = []
        if (root.shellRoot) root.shellRoot.projectDirty = true
        return true
    }
    function applyCanvasHistory(entry, redo) {
        if (root.shellRoot && typeof root.shellRoot.denyLegacyModernWrite === "function" && root.shellRoot.denyLegacyModernWrite(null)) return false
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        const receipt = entry.canvasReceipt
        if (!ctrl || !ctrl.hasEditingSession || !receipt || page.id !== receipt.pageId
                || root.kitBindingSnapshot() !== (redo ? entry.beforeBindings : entry.afterBindings)) {
            root.showStatus("无法撤销或重做：工程或绑定已变化")
            return false
        }
        const prevIds = (root.selectedWidgetIds || []).slice()
        const single = root.canvasWidgets[root.selectedWidgetIndex]
        if (single && prevIds.indexOf(single.id) < 0) prevIds.push(single.id)
        let ok = false
        root._syncingFromController = true
        try {
            ok = ctrl.applyEditingCanvasHistory(receipt, redo, ctrl.editingRevision)
        } finally {
            root._syncingFromController = false
        }
        if (!ok) {
            root.showStatus("无法撤销或重做：" + (ctrl.lastError || "工程修订已变化"))
            return false
        }
        // The canonical document has been restored. Reprojection can initialize
        // absent binding entries; restore the exact history overlay again after it.
        // Never mutate the receipt, or adjacent undo/redo preconditions diverge.
        const snapshot = redo ? entry.afterBindings : entry.beforeBindings
        root.restoreHistoryBindingProjection(snapshot)
        root.reloadFromEditingDocument()
        root.restoreHistoryBindingProjection(snapshot)
        const restored = root.canvasWidgets.filter(function(w) {
            return w && prevIds.indexOf(w.id) >= 0
        }).map(function(w) { return w.id })
        root.setWidgetSelection(restored, restored.length > 1)
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true
            root.shellRoot.inspectorRevision += 1
        }
        return true
    }
    function undo() {
        if (root._undoStack.length === 0) return false
        const stack = root._undoStack.slice()
        const entry = stack.pop()
        const redoStack = root._redoStack.slice()
        if (!(entry.kitReceipt ? root.applyKitHistory(entry, false)
                              : root.applyCanvasHistory(entry, false))) return false
        redoStack.push(entry)
        root._undoStack = stack
        root._redoStack = redoStack
        return true
    }
    function redo() {
        if (root._redoStack.length === 0) return false
        const redoStack = root._redoStack.slice()
        const entry = redoStack.pop()
        const stack = root._undoStack.slice()
        if (!(entry.kitReceipt ? root.applyKitHistory(entry, true)
                              : root.applyCanvasHistory(entry, true))) return false
        stack.push(entry)
        root._redoStack = redoStack
        root._undoStack = stack
        return true
    }
    // 方向键微调：dx/dy 为画布坐标增量（按住 Shift 走 10px）。
    function nudgeSelected(dx, dy) {
        const i = root.selectedWidgetIndex
        if (i < 0 || i >= root.canvasWidgets.length) return false
        const w = root.canvasWidgets[i]
        return root.updateWidgetPos(i, (w.x || 0) + dx, (w.y || 0) + dy)
    }

    // ── 批量排版：框选、对齐、分布（#1177「组态编辑要能批量排版」）────────────
    property var marqueeRect: null   // 框选橡皮筋（画布坐标系），null 表示未在框选

    // 选中与矩形相交的全部图元（框选）。
    function selectWidgetsInRect(rect) {
        if (!rect || rect.w <= 0 || rect.h <= 0) {
            root.clearWidgetSelection()
            return
        }
        const ids = []
        for (let i = 0; i < root.canvasWidgets.length; ++i) {
            const w = root.canvasWidgets[i]
            if (!w) continue
            const x1 = w.x || 0, y1 = w.y || 0
            const x2 = x1 + (w.w || 0), y2 = y1 + (w.h || 0)
            if (x1 < rect.x + rect.w && x2 > rect.x && y1 < rect.y + rect.h && y2 > rect.y)
                ids.push(w.id)
        }
        root.setWidgetSelection(ids, ids.length > 1)
    }

    // 所有选择入口统一经此函数写入：按当前 canvasWidgets 过滤旧 id，
    // 同步 multiSelect / selectedWidgetIds / selectedWidgetIndex，再刷新检查器投影。
    function setWidgetSelection(ids, multiMode) {
        const valid = root.canvasWidgets.filter(function (w) { return w && (ids || []).indexOf(w.id) >= 0 })
        root.multiSelect = !!multiMode || valid.length > 1
        root.selectedWidgetIds = root.multiSelect ? valid.map(function (w) { return w.id }) : []
        root.selectedWidgetIndex = !root.multiSelect && valid.length === 1
            ? root.canvasWidgets.indexOf(valid[0]) : -1
        root.applyWidgetSelection()
    }

    // 当前参与批量操作的图元索引：多选集合，或单选。
    function _selectedIndexes() {
        const ids = root.multiSelect ? (root.selectedWidgetIds || []).slice() : []
        const idx = []
        for (let i = 0; i < root.canvasWidgets.length; ++i) {
            const w = root.canvasWidgets[i]
            if (w && (root.multiSelect ? ids.indexOf(w.id) >= 0 : i === root.selectedWidgetIndex))
                idx.push(i)
        }
        return idx
    }

    // 工艺连接：用户显式选源→选目标，连接是工程事实（存源 widget.connections），
    // 经 Controller 页级原子提交（带 revision 校验），不在 QML 造第二事实源。
    property string connectionSourceId: ""
    readonly property var allConnections: {
        const out = []
        for (let i = 0; i < root.canvasWidgets.length; ++i) {
            const w = root.canvasWidgets[i]
            const cs = (w && w.connections) ? w.connections : []
            for (let k = 0; k < cs.length; ++k) {
                const c = cs[k] || {}
                if (!c.fromId || !c.toId) continue
                out.push({ id: c.id, fromId: c.fromId, toId: c.toId,
                           fromPort: c.fromPort || "out", toPort: c.toPort || "in",
                           medium: c.medium || "water", kind: c.kind || "process" })
            }
        }
        return out
    }
    function widgetById(widgetId) {
        for (let i = 0; i < root.canvasWidgets.length; ++i)
            if (root.canvasWidgets[i] && root.canvasWidgets[i].id === widgetId)
                return root.canvasWidgets[i]
        return null
    }
    property string connectionSourcePort: "out"
    function beginConnection(widgetId, portName) {
        root.connectionSourceId = widgetId ? String(widgetId) : ""
        root.connectionSourcePort = String(portName || "out")
        root.showStatus(root.connectionSourceId
            ? "已选" + Geometry.portLabel(root.connectionSourcePort) + "，请点击目标图元或入口端口（Esc 取消）"
            : "")
    }
    function finishConnection(targetId, portName) {
        const src = root.connectionSourceId
        const srcPort = root.connectionSourcePort || "out"
        const dstPort = String(portName || "in")
        root.connectionSourceId = ""
        root.connectionSourcePort = "out"
        if (!src || !targetId || src === targetId) return false
        const ctrl = projectDocumentController
        if (!ctrl || !ctrl.hasEditingSession || typeof ctrl.syncEditingPageItems !== "function") {
            root.showStatus("当前工程不支持连接编辑")
            return false
        }
        const pageId = root.currentPageId ? String(root.currentPageId) : ""
        if (!pageId) return false
        const items = root.canvasWidgets.slice()
        let changed = false
        for (let i = 0; i < items.length; ++i) {
            if (items[i].id !== src) continue
            const cs = root.readList(items[i].connections, "widget.connections").valid
                ? root.readList(items[i].connections, "widget.connections").value : []
            const duplicate = cs.some(function (c) {
                return c && c.toId === targetId && (c.toPort || "in") === dstPort
            })
            if (!duplicate) {
                cs.push({ id: "conn-" + src + "-" + srcPort + "-" + targetId + "-" + dstPort,
                          fromId: src, toId: targetId, fromPort: srcPort, toPort: dstPort,
                          medium: "water", kind: "process" })
                items[i] = Object.assign({}, items[i], { connections: cs })
                changed = true
            }
            break
        }
        if (!changed) return false
        if (!root.commitCanvasEdit(items)) return false
        root.showStatus("已连接两个图元；可保存重开核对拓扑")
        return true
    }

    // 组合：把当前选中的成员标为同一组（稳定 groupId，Kit 落位已用同一契约）。
    // 组合是工程事实（写进 item 并序列化），不是纯 UI 选择集。
    function groupSelection() {
        const idx = root._selectedIndexes()
        if (idx.length < 2) return false
        const next = root.canvasWidgets.slice()
        const groupId = "group-" + root.nextUniqueWidgetId() + "-" + Date.now()
        for (let k = 0; k < idx.length; ++k) {
            const w = next[idx[k]]
            next[idx[k]] = Object.assign({}, w, { groupId: groupId })
        }
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) root.shellRoot.projectDirty = true
        root.showStatus("已组合 " + idx.length + " 个图元")
        return true
    }

    // 拆分：移除所选成员的组标记；不影响其几何、属性或绑定。
    function ungroupSelection() {
        const idx = root._selectedIndexes()
        if (idx.length === 0) return false
        const next = root.canvasWidgets.slice()
        let changed = 0
        for (let k = 0; k < idx.length; ++k) {
            const w = next[idx[k]]
            if (w && w.groupId) {
                const copy = Object.assign({}, w)
                delete copy.groupId
                next[idx[k]] = copy
                ++changed
            }
        }
        if (changed === 0) return false
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) root.shellRoot.projectDirty = true
        root.showStatus("已拆散 " + changed + " 个图元的组合")
        return true
    }

    // 点选某成员时联动选中同组其他成员（整体选中），让组合在交互上真正是一个单元。
    function selectGroupOf(widgetId) {
        const src = root.canvasWidgets.find(function (w) { return w && w.id === widgetId })
        if (!src || !src.groupId) return false
        const ids = root.canvasWidgets.filter(function (w) {
            return w && w.groupId === src.groupId
        }).map(function (w) { return w.id })
        if (ids.length < 2) return false
        root.setWidgetSelection(ids, true)
        return true
    }

    // 对齐：多选时对齐到选区边界，单选时对齐到页面。
    function alignSelected(mode) {
        const idx = root._selectedIndexes()
        if (idx.length === 0) return false
        const next = root.canvasWidgets.slice()
        const positions = Geometry.alignPositions(next, idx, mode,
            root.currentPageWidth || 1920, root.currentPageHeight || 1080)
        for (let k = 0; k < positions.length; ++k) {
            const p = positions[k]
            next[p.index] = Object.assign({}, next[p.index], { x: p.x, y: p.y })
        }
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) root.shellRoot.projectDirty = true
        return true
    }

    // 分布：至少 3 个；首尾不动，中间等间距。
    function distributeSelected(axis) {
        const idx = root._selectedIndexes()
        if (idx.length < 3) return false
        const next = root.canvasWidgets.slice()
        const patches = Geometry.distributePositions(next, idx, axis)
        for (let k = 0; k < patches.length; ++k) {
            const p = patches[k]
            next[p.index] = Object.assign({}, next[p.index])
            next[p.index][p.key] = p.value
        }
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) root.shellRoot.projectDirty = true
        return true
    }

    // 画布键盘操作：仅当画布持有焦点时生效（检查器输入框获焦即自动让出）。
    Keys.onPressed: function (event) {
        const ctrl = (event.modifiers & Qt.ControlModifier) !== 0
        const shift = (event.modifiers & Qt.ShiftModifier) !== 0
        if (event.key === Qt.Key_Escape && root.connectionSourceId.length > 0) {
            root.connectionSourceId = ""
            root.showStatus("已取消连接")
            event.accepted = true
            return
        }
        if (ctrl && event.key === Qt.Key_Z) {
            if (shift) root.redo(); else root.undo()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_Y) {
            root.redo()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_S) {
            root.saveRequested()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_A) {
            root.selectAllWidgets()
            event.accepted = true
        } else if (ctrl && event.key === Qt.Key_D) {
            root.duplicateSelectedWidget()
            event.accepted = true
        } else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
            root.removeSelectedWidgets()
            event.accepted = true
        } else if (event.key === Qt.Key_Escape) {
            if (root.armedAsset) {
                root.armedAsset = null
                root.showStatus("已取消放置")
                event.accepted = true
                return
            }
            root.clearWidgetSelection()
            event.accepted = true
        } else if (event.key === Qt.Key_Left) {
            root.nudgeSelected(shift ? -10 : -1, 0)
            event.accepted = true
        } else if (event.key === Qt.Key_Right) {
            root.nudgeSelected(shift ? 10 : 1, 0)
            event.accepted = true
        } else if (event.key === Qt.Key_Up) {
            root.nudgeSelected(0, shift ? -10 : -1)
            event.accepted = true
        } else if (event.key === Qt.Key_Down) {
            root.nudgeSelected(0, shift ? 10 : 1)
            event.accepted = true
        }
    }

    // 图元右键上下文菜单：结构性操作不必再回工具栏。
    Menu {
        id: canvasContextMenu
        objectName: "canvasContextMenu"

        MenuItem {
            text: "置顶"
            enabled: root.selectedWidgetIndex >= 0
            onTriggered: root.bringToFront()
        }
        MenuItem {
            text: "置底"
            enabled: root.selectedWidgetIndex >= 0
            onTriggered: root.sendToBack()
        }
        MenuSeparator { }
        MenuItem {
            text: "复制图元（保留原绑定，Ctrl+D）"
            enabled: root.selectedWidgetIndex >= 0
            onTriggered: root.duplicateSelectedWidget()
        }
        MenuItem {
            text: "删除（Delete）"
            enabled: root.selectedWidgetIndex >= 0 || root.selectedWidgetIds.length > 0
            onTriggered: root.removeSelectedWidgets()
        }
        MenuSeparator { }
        MenuItem {
            text: "左对齐"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("left")
        }
        MenuItem {
            text: "水平居中"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("hcenter")
        }
        MenuItem {
            text: "右对齐"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("right")
        }
        MenuItem {
            text: "顶对齐"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("top")
        }
        MenuItem {
            text: "垂直居中"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("vcenter")
        }
        MenuItem {
            text: "底对齐"
            enabled: root._selectedIndexes().length >= 1
            onTriggered: root.alignSelected("bottom")
        }
        MenuItem {
            text: "水平等间距"
            enabled: root._selectedIndexes().length >= 3
            onTriggered: root.distributeSelected("h")
        }
        MenuItem {
            text: "垂直等间距"
            enabled: root._selectedIndexes().length >= 3
            onTriggered: root.distributeSelected("v")
        }
        MenuSeparator { }
        MenuItem {
            text: "撤销（Ctrl+Z）"
            enabled: root.canUndo
            onTriggered: root.undo()
        }
        MenuItem {
            text: "重做（Ctrl+Y）"
            enabled: root.canRedo
            onTriggered: root.redo()
        }
    }

    // #1177 GUI 打磨：按类型删除该类型的全部画布实例（来自 modelInstances「删除全部实例」批量操作）。
    // 仅修改内存本地模型，待 saveCanvasLayout 落盘 .hy；导航回 canvas 受 _canvasLoadedProjectId 守卫不重载，删除保留。
    function removeCanvasWidgetsByType(typeId) {
        if (!typeId) return
        const arr = canvasWidgets.filter(function (w) { return (w.componentType || w.assetId || "") !== typeId })
        if (!root.commitCanvasEdit(arr)) return
        root.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
    }

    // #1177 缺陷修复：单调唯一 id 生成，绝不依赖数组长度。删除图元后长度变小，
    // 若按长度生成 "wN" 会与现存 wN 碰撞，破坏 objectId 唯一性（选中与逐对象 Binding 存储依赖此契约）。
    function nextUniqueWidgetId() {
        const ctrl = typeof projectDocumentController !== "undefined" ? projectDocumentController : null
        if (ctrl && ctrl.hasEditingSession && typeof ctrl.allocateEditingItemId === "function")
            return ctrl.allocateEditingItemId()
        let maxN = 0
        for (let i = 0; i < root.canvasWidgets.length; ++i) {
            const id = root.canvasWidgets[i] && root.canvasWidgets[i].id
            if (typeof id === "string" && id.length > 1 && id.charAt(0) === "w") {
                const tail = id.slice(1)
                if (/^\d+$/.test(tail)) {
                    const n = parseInt(tail, 10)
                    if (n > maxN) maxN = n
                }
            }
        }
        return "w" + (maxN + 1)
    }
    // #1177 GUI 打磨：画布多选 + 批量删除实例的选择集操作。
    function toggleWidgetSelected(id) {
        if (!id) return
        const ids = root._selectedIndexes().map(function (i) { return root.canvasWidgets[i].id })
        const i = ids.indexOf(id)
        if (i >= 0) ids.splice(i, 1); else ids.push(id)
        root.setWidgetSelection(ids, true)
    }
    function selectAllWidgets() {
        const ids = root.canvasWidgets.filter(function (w) { return w && w.id })
            .map(function (w) { return w.id })
        root.setWidgetSelection(ids, ids.length > 1)
    }
    function clearWidgetSelection() { root.setWidgetSelection([], false) }
    function removeCanvasWidgetsByIds(ids) {
        if (!ids || !ids.length) return false
        const set = {}
        for (const id of ids) set[id] = true
        const before = root.canvasWidgets.length
        const arr = canvasWidgets.filter(function (w) { return !set[w.id] })
        if (arr.length === before) return false
        if (!root.commitCanvasEdit(arr)) return false
        root.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = arr
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
        return true
    }
    function removeSelectedWidgets() {
        const ids = root._selectedIndexes().map(function (i) { return root.canvasWidgets[i].id })
        if (!root.removeCanvasWidgetsByIds(ids)) return false
        root.clearWidgetSelection()
        return true
    }

    // #1177 GUI 打磨：画布对齐辅助——拖拽实例时与「其它实例 / 页面中心」的边、中轴线对齐并显示对齐线，
    // 否则吸附到网格（canvasGridSize）。返回吸附后的坐标与对齐线集合（画布局部坐标，随缩放）。
    property int canvasGridSize: 8
    // 网格步长随缩放自适应：保持屏幕间距在 ~16–40px，使各 zoom 下都呈现专业网格密度。
    function effectiveGridStep() {
        var scale = canvasZoom / 100.0
        var step = 20
        while (step * scale < 16 && step < 320) step *= 2
        while (step * scale > 40 && step > 5) step /= 2
        return step
    }
    property int alignThreshold: 6
    property int draggingWidgetIndex: -1
    property var alignGuides: []
    // Group drag is a transient visual offset. Never replace the Repeater
    // model or advance the canonical document while a pointer grab is active.
    property var groupDragPreview: null
    function groupDragOffset(widgetId) {
        const p = root.groupDragPreview
        return p && p.ids.indexOf(widgetId) >= 0
            ? { x: p.dx, y: p.dy } : { x: 0, y: 0 }
    }
    function widgetForConnectionPreview(w) {
        if (!w) return null
        const offset = root.groupDragOffset(w.id)
        return Object.assign({}, w, { x: w.x + offset.x, y: w.y + offset.y })
    }
    function beginGroupDrag(widgetId) {
        root.cancelGroupDrag()
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        const source = root.widgetById(widgetId)
        if (!ctrl || !ctrl.hasEditingSession || !page.id || !source || !source.groupId)
            return false
        const ids = root.canvasWidgets.filter(function(w) {
            return w && w.groupId === source.groupId
        }).map(function(w) { return w.id })
        if (ids.length < 2) return false
        root.setWidgetSelection(ids, true)
        root.groupDragPreview = { ids: ids, groupId: source.groupId, dx: 0, dy: 0,
            revision: ctrl.editingRevision, projectId: root.projectId, pageId: page.id }
        return true
    }
    function groupDragContextMatches(p) {
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        return !!p && !!ctrl && ctrl.hasEditingSession && p.projectId === root.projectId
            && p.pageId === page.id && p.revision === ctrl.editingRevision
    }
    function previewGroupDrag(dx, dy) {
        const p = root.groupDragPreview
        if (!root.groupDragContextMatches(p) || !isFinite(dx) || !isFinite(dy)) {
            root.cancelGroupDrag()
            return false
        }
        root.groupDragPreview = Object.assign({}, p, { dx: Math.round(dx), dy: Math.round(dy) })
        return true
    }
    function cancelGroupDrag() {
        root.groupDragPreview = null
    }
    function finishGroupDrag() {
        const p = root.groupDragPreview
        root.cancelGroupDrag()
        if (!root.groupDragContextMatches(p)) return false
        if (p.dx === 0 && p.dy === 0) return false
        const next = root.canvasWidgets.slice()
        for (let i = 0; i < p.ids.length; ++i) {
            const idx = root.findWidgetIndexById(p.ids[i])
            if (idx < 0 || next[idx].groupId !== p.groupId) {
                root.showStatus("组合已变化，请重新拖动")
                return false
            }
            const w = next[idx]
            next[idx] = Object.assign({}, w, { x: w.x + p.dx, y: w.y + p.dy })
        }
        return root.commitCanvasEdit(next)
    }
    function computeAlignSnap(idx, x, y, w, h) {
        return Geometry.snapPosition(root.canvasWidgets, idx, x, y, w, h,
            root.alignThreshold, root.canvasGridSize,
            root.currentPageWidth || 0, root.currentPageHeight || 0)
    }

    // #1177 阶段 B：widgetInfo 携带资产组件信息（fromAssetCatalog / designerEntryUri / defaultProperties）。
    // 资产组件按 catalog 指定的 designerEntryUri 真实渲染；非资产组件维持既有 4 类型 mock 轮询。
    // Use the exact package's declared targets, not its optional default bindings.
    // Unknown or legacy catalogs keep the existing compatibility path.
    function insertedBindingTargets(info) {
        const legacy = root.readList(info.bindingModels, "bindingModels").value.filter(function (b) {
            return b && typeof b.targetProperty === "string"
        }).map(function (b) { return b.targetProperty })
        if (!info.fromAssetCatalog || info.catalogSource !== "installed"
                || !info.id || !info.version
                || typeof projectDocumentController === "undefined"
                || !projectDocumentController || !projectDocumentController.assetCatalog)
            return legacy
        const cat = projectDocumentController.assetCatalog() || {}
        const matches = root.readList(cat.components, "components").value.filter(function (c) {
            return c && c.id === info.id && c.version === info.version
                && c.type === info.type && c.designerEntryUri === info.designerEntryUri
                && c.runtimeEntryUri === info.runtimeEntryUri
        })
        if (matches.length !== 1) return legacy
        const ids = root.readList(matches[0].bindablePropertyIds, "bindablePropertyIds")
        if (!ids.present || !ids.valid || ids.value.some(function (id, i, all) {
            return typeof id !== "string" || !id.length || all.indexOf(id) !== i
        })) return legacy
        return ids.value
    }

    function addCanvasWidget(label, x, y, objectId, widgetInfo) {
        const info = widgetInfo || {}
        const isAsset = !!info.fromAssetCatalog
        const modern = ModernPresentation.identity(info.type, info.id || info.assetId)
        if (modern) {
            if (root.shellRoot) { root.showStatus("新图元放置能力尚未开放"); return false }
            const catalog = projectDocumentController ? projectDocumentController.assetCatalog() : ({})
            const exact = (catalog.components || []).filter(c => ModernPresentation.definitionMatches(modern, c))
            if (!isAsset || info.catalogSource !== "installed" || !ModernPresentation.definitionMatches(modern, info)
                    || exact.length !== 1) {
                root.showStatus("新工业表现图元身份或安装目录不可验证，工程未修改")
                return false
            }
        }
        const size = info.defaultSize || {}
        const srcProps = info.defaultProperties || {}
        const mergedProps = Object.assign({}, srcProps)
        // #1177 模型驱动复用：资产组件落位即消费 materializeComponentInstance，继承类型默认
        // bindingModels（有效 = 类型默认 ∪ 实例覆盖；此处实例覆盖为空 → 纯继承），而非逐 item 重写。
        let effectiveBindings = info.bindingModels || []
        if (isAsset && effectiveBindings.length && typeof projectDocumentController !== "undefined"
            && projectDocumentController && projectDocumentController.materializeComponentInstance) {
            const eff = projectDocumentController.materializeComponentInstance(
                info.defaultProperties || {}, info.bindingModels, {}, [])
            if (eff.bindingModels && eff.bindingModels.length) effectiveBindings = eff.bindingModels
        }
        const _uri = info.designerEntryUri || ""
        if (!modern && mergedProps.title === undefined) mergedProps.title = (info.displayName || info.type || "资产组件")
        // 新表现类型直接消费可信定义的显式默认属性，不注入模拟读数或通用 body。
        if (modern) {
            const catalog = projectDocumentController.assetCatalog()
            const def = (catalog.components || []).find(c => ModernPresentation.definitionMatches(modern, c))
            for (const key of Object.keys(def.defaultProperties || {}))
                if (mergedProps[key] === undefined) mergedProps[key] = def.defaultProperties[key]
        } else if (_uri.indexOf("HyIndustrialPumpPreview") >= 0) {
            if (mergedProps.running === undefined) mergedProps.running = true
            if (mergedProps.fault === undefined) mergedProps.fault = false
            if (mergedProps.pressure === undefined) mergedProps.pressure = 0.42
            if (mergedProps.flow === undefined) mergedProps.flow = 125
        } else if (_uri.indexOf("HyIndustrialMetricCardPreview") >= 0) {
            if (mergedProps.unit === undefined) mergedProps.unit = "MPa"
            if (mergedProps.value === undefined) mergedProps.value = 0.42
            if (mergedProps.status === undefined) mergedProps.status = "normal"
        } else if (_uri.indexOf("HyIndustrialStatusLightPreview") >= 0) {
            if (mergedProps.label === undefined) mergedProps.label = (info.displayName || "状态灯")
            if (mergedProps.on === undefined) mergedProps.on = true
            if (mergedProps.status === undefined) mergedProps.status = "normal"
        } else if (_uri.indexOf("HyIndustrialLabeledValuePreview") >= 0) {
            if (mergedProps.label === undefined) mergedProps.label = (info.displayName || "指标")
            if (mergedProps.value === undefined) mergedProps.value = "--"
            if (mergedProps.unit === undefined) mergedProps.unit = ""
            if (mergedProps.status === undefined) mergedProps.status = "normal"
        } else {
            if (mergedProps.body === undefined) mergedProps.body = (info.description || info.type || "")
        }
        const next = canvasWidgets.slice()
        let type, lbl, col
        if (isAsset) {
            type = info.type || "Asset"
            lbl = label ? label : (info.displayName || info.type || "资产组件")
            col = tokens.pageSurfaceRaised
        } else {
            // An explicit library choice is authoritative. The old fallback
            // rotated Button/Text/Indicator/Gauge regardless of which widget
            // the user clicked, producing a different object than requested.
            const requestedType = String(info.type || "")
            let matched = null
            for (let i = 0; i < _widgetTypes.length; ++i) {
                if (_widgetTypes[i].type === requestedType) {
                    matched = _widgetTypes[i]
                    break
                }
            }
            if (requestedType.length > 0) {
                type = requestedType
                lbl = label || info.displayName || (matched ? matched.label : requestedType)
                col = matched ? matched.color : tokens.pageSurfaceRaised
            } else {
                // Only the legacy explicit "insert generic" path (which
                // supplies no type) retains the historical cycling behavior.
                const t = _widgetTypes[_insertTypeCursor % _widgetTypes.length]
                type = t.type
                lbl = label || t.label
                col = t.color
                _insertTypeCursor++
            }
        }
        next.push({
            id: (objectId && objectId.length > 0) ? objectId : root.nextUniqueWidgetId(),
            type: type,
            label: lbl,
            displayLabel: lbl,
            x: Math.round(x),
            y: Math.round(y),
            w: Math.round(size.width || (isAsset ? 200 : 120)),
            h: Math.round(size.height || (isAsset ? 110 : 56)),
            color: col,
            fromAssetCatalog: isAsset,
            designerEntryUri: info.designerEntryUri || "",
            runtimeEntryUri: info.runtimeEntryUri || "",
            // #1177 模型创作 UI 打磨：所有落位实例记录其类型标识（componentType=info.type）与来源 id
            // （assetId=info.id，资产/用户类型统一），使「类型→实例」跳转可按类型高亮、且重载画布时
            // 能按 id 在合并目录（内置∪本工程）中重新解析并重算继承（用户类型亦参与传播）。
            assetId: info.id || info.assetId || "",
            componentType: info.type || "",
            // #1177 版本化模板：记录实例化时的来源类型版本（sourceVersion）+ 是否随类型自动继承（inherit）。
            // 默认 inherit=true（重载时按当前目录重算继承）；canvas 可冻结为 false 以钉定某版本快照。
            sourceVersion: info.version || "",
            assetSource: info.catalogSource || "",
            inherit: true,
            // Kit 层级：套件落位的成员保留 kitId/groupId，使一组对象在画布上
            // 仍是同一套件的实例，可作为整体选中/移动/复制（HY-ARCH-MODEL-DESIGN-001 §16.4）。
            kitId: info.kitId || "",
            groupId: info.groupId || "",
            // 对象投影：从模型实例放到画面的图元引用该实例及其成员，
            // 不再是与工业对象无关的空白卡片（§14.5.2）。
            // 工艺连接：只存在源图元上，目标以稳定 id 引用，避免两端重复事实源。
            // 从工程项/拖放载荷恢复时保留已持久化的连接（含 fromPort/toPort）。
            connections: (info.connections || []).slice(),
            objectRef: info.objectRef || "",
            objectName: info.objectName || "",
            objectTypeId: info.objectTypeId || "",
            memberRefs: info.memberRefs || [],
            componentProperties: mergedProps,
            bindingModels: effectiveBindings,
            bindableProperties: root.insertedBindingTargets(info)
        })
        if (!root.commitCanvasEdit(next)) return false
        root.setWidgetSelection([next[next.length - 1].id], false)
        if (root.shellRoot) root.shellRoot.projectDirty = true
        return true
    }

    property var pendingKitRequest: null
    function addCanvasKit(kitInfo, baseX, baseY) {
        if (root.shellRoot && typeof root.shellRoot.denyLegacyModernWrite === "function" && root.shellRoot.denyLegacyModernWrite(null)) return false
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        if (!ctrl || !ctrl.hasEditingSession || typeof ctrl.insertEditingAssetKit !== "function"
                || !page.id || !kitInfo || !kitInfo.id || !kitInfo.version) {
            root.showStatus("无法插入套件：缺少有效工程、画面或资产版本")
            return false
        }
        // The drag payload is not an authority for the kit's contents.
        const catalog = ctrl.assetCatalog() || {}
        const matches = root.readList(catalog.kits, "kits").value.filter(function (kit) {
            return kit && kit.id === kitInfo.id && kit.version === kitInfo.version
        })
        if (matches.length !== 1) {
            root.showStatus("无法插入套件：资产标识或精确版本不可用")
            return false
        }
        const kit = matches[0]
        root.pendingKitRequest = { kit: kit, pageId: page.id, projectId: root.projectId,
            revision: ctrl.editingRevision, x: Math.round(baseX), y: Math.round(baseY) }
        kitInstanceName.text = String(kit.name || kit.id || "设备套件")
        kitInsertDialog.open()
        // Opening a preview does not constitute an insertion.
        return false
    }
    function kitBindingSnapshot() {
        const store = root.shellRoot && root.shellRoot.objectBindings
            ? root.shellRoot.objectBindings : root.objectBindings
        // Map key ordering is not binding semantics; absence and [] are.
        const ordered = Object.create(null)
        for (const key of Object.keys(store || {}).sort()) ordered[key] = store[key]
        return JSON.stringify(ordered)
    }
    function restoreHistoryBindingProjection(snapshot) {
        const restored = JSON.parse(snapshot)
        if (root.shellRoot && root.shellRoot.objectBindings !== undefined)
            root.shellRoot.objectBindings = restored
        else
            root.objectBindings = restored
    }
    function commitCanvasKit() {
        const request = root.pendingKitRequest
        root.pendingKitRequest = null
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        if (!request || !ctrl || root.projectId !== request.projectId
                || page.id !== request.pageId || ctrl.editingRevision !== request.revision) {
            root.showStatus("无法插入套件：工程或画面已变化")
            return
        }
        const beforeBindings = root.kitBindingSnapshot()
        const receipt = ctrl.insertEditingAssetKit(request.pageId, request.kit.id, request.kit.version,
            kitInstanceName.text, request.x, request.y, request.revision)
        if (!receipt || !receipt.groupId) {
            root.showStatus("无法插入套件：" + (ctrl.lastError || "资产或点位配置无效"))
            return
        }
        root.reloadFromEditingDocument()
        const ids = root.readList(receipt.items, "kit.items").value.map(function (item) { return item.id })
        const stack = root._undoStack.slice()
        stack.push({ kitReceipt: receipt, beforeBindings: beforeBindings, afterBindings: root.kitBindingSnapshot() })
        while (stack.length > 50) stack.shift()
        root._undoStack = stack
        root._redoStack = []
        root.setWidgetSelection(ids, ids.length > 1)
        root.armedAsset = null
        libraryOverlay.visible = false
        if (root.shellRoot) root.shellRoot.projectDirty = true
        root.showStatus("已插入套件及独立点位；请配置数据来源与绑定")
    }
    function applyKitHistory(entry, redo) {
        if (root.shellRoot && typeof root.shellRoot.denyLegacyModernWrite === "function" && root.shellRoot.denyLegacyModernWrite(null)) return false
        const ctrl = projectDocumentController
        const page = root._loadedPages[root.currentPageIndex] || {}
        if (!ctrl || !ctrl.hasEditingSession || page.id !== entry.kitReceipt.pageId
                || root.kitBindingSnapshot() !== (redo ? entry.beforeBindings : entry.afterBindings)
                || !ctrl.applyEditingAssetKitHistory(entry.kitReceipt, redo, ctrl.editingRevision)) {
            root.showStatus("无法撤销或重做套件：工程或点位引用已变化")
            return false
        }
        const ids = root.readList(entry.kitReceipt.items, "kit.items").value.map(function (item) { return item.id })
        const snapshot = redo ? entry.afterBindings : entry.beforeBindings
        root.restoreHistoryBindingProjection(snapshot)
        root.reloadFromEditingDocument()
        root.restoreHistoryBindingProjection(snapshot)
        root.setWidgetSelection(redo ? ids : [], redo && ids.length > 1)
        if (root.shellRoot) root.shellRoot.projectDirty = true
        return true
    }

    // #1177 G1：按稳定 id 解析当前画布索引（不依赖选中位置），供 proxy.syncLayer 写回时定位权威对象。
    function findWidgetIndexById(id) {
        for (let i = 0; i < canvasWidgets.length; ++i) {
            if (canvasWidgets[i].id === id) return i
        }
        return -1
    }

    // #1177 D-2/G1：把选中元件投影成“活的” selectedItem，供 Inspector 读取真实属性并把编辑写回。
    // 关键不变量：写回必须以稳定 w.id 定位，绝不能以 proxy 创建时、或迟到提交时的
    // selectedWidgetIndex 定位——否则“选中A→编辑A→切到B/重排/删除→A 的迟到提交”会把
    // A 的编辑误写到 B。对象已删除/不存在时拒绝写入（过期代理 fail-closed）。
    function bindingTargetsForWidget(w) {
        const modern = ModernPresentation.identity(w.type || w.componentType, w.assetId)
        if (modern) {
            if (root.shellRoot) return []
            // The new asset's read-only target contract is derived from its exact
            // installed definition, not the old default-binding/instance cache.
            if (!ModernPresentation.designItemMatches(modern, w)
                    || typeof projectDocumentController === "undefined" || !projectDocumentController) return []
            const catalog = projectDocumentController.assetCatalog() || {}
            const matches = (catalog.components || []).filter(c => ModernPresentation.definitionMatches(modern, c))
            if (matches.length !== 1) return []
            const ids = root.readList(matches[0].bindablePropertyIds, "bindablePropertyIds")
            return ids.valid && ids.present && ids.value.every(function(id,i,all) {
                return typeof id === "string" && id.length > 0 && all.indexOf(id) === i
            }) ? ids.value : []
        }
        const old = root.readList(w.bindableProperties, "bindableProperties")
        const legacy = old.valid ? old.value : []
        // 历史内置资产只读编辑投影，不修改锁定版本或工程自定义类型。
        if (w.fromAssetCatalog || w.sourceVersion || w.assetSource
                || !w.assetId || root.isProjectComponent(w))
            return legacy
        const builtins = {
            "component.industrial.pump": "IndustrialPump",
            "component.industrial.tank": "IndustrialTank",
            "component.industrial.valve": "IndustrialValve",
            "component.industrial.pipe": "IndustrialPipe",
            "component.industrial.metric-card": "IndustrialMetricCard",
            "component.industrial.labeled-value": "IndustrialLabeledValue",
            "component.industrial.status-light": "IndustrialStatusLight"
        }
        const id = String(w.assetId)
        const type = builtins[id]
        if (typeof type !== "string" || type !== w.type || typeof projectDocumentController === "undefined"
                || !projectDocumentController || !projectDocumentController.assetCatalog
                || !projectDocumentController.componentSchemaFor)
            return legacy
        const catalog = projectDocumentController.assetCatalog() || {}
        const matches = root.readList(catalog.components, "components").value.filter(function (c) {
            return c && String(c.id || "") === id
        })
        if (matches.length !== 1 || matches[0].type !== type
                || String(matches[0].version || "") !== "0.1.0"
                || !matches[0].designerEntryUri || !matches[0].runtimeEntryUri)
            return legacy
        const schema = projectDocumentController.componentSchemaFor(type) || {}
        if (schema.type !== type) return legacy
        const props = root.readList(schema.properties, "componentSchema.properties")
        if (!props.valid || !props.present) return legacy
        const targets = []
        for (let i = 0; i < props.value.length; ++i) {
            const p = props.value[i]
            if (!p || p.kind !== "bindable" || typeof p.id !== "string" || !p.id.length) continue
            if (targets.indexOf(p.id) < 0) targets.push(p.id)
        }
        return targets.length > 0 ? targets : legacy
    }

    function applyWidgetSelection() {
        if (selectedWidgetIndex >= 0 && selectedWidgetIndex < canvasWidgets.length) {
            const w = canvasWidgets[selectedWidgetIndex]
            const stableId = w.id
            const bindingTargets = root.bindingTargetsForWidget(w)
            // 只给用户可读名称：不拼 undefined，不暴露内部 type/id。
            const displayLabel = (w.displayLabel && String(w.displayLabel).length > 0)
                ? String(w.displayLabel) : String(w.label || "未命名图元")
            const proxy = {
                nodeId: stableId,
                nodeKind: w.componentType || "widget",
                nodeLabel: displayLabel,
                editableProperties: w.editableProperties || {},
                bindableProperties: bindingTargets,
                actions: w.actions || [],
                actionModels: w.actionModels || [],
                nodeData: {
                    properties: Object.assign({}, w.componentProperties || {}),
                    bindings: Object.assign({}, w.bindings || {}),
                    bindingModels: (w.bindingModels || []).slice(),
                    actions: w.actions || [],
                    actionModels: w.actionModels || []
                },
                // 迟到提交用稳定 id 解析当前索引；对象已删除/不存在则拒绝写入（过期代理 fail-closed）。
                syncLayer: function () {
                    const idx = findWidgetIndexById(stableId)
                    if (idx < 0) {
                        console.warn("applyWidgetSelection.syncLayer: stale proxy for '" + stableId + "' ignored (no current widget)")
                        return
                    }
                    updateWidgetProperties(idx, proxy.nodeData.properties)
                    updateWidgetBindings(idx, proxy.nodeData.bindingModels)
                }
            }
            root.selectedItem = proxy
            // 透传给外壳，供 Inspector 编辑（与已有 legacy 节点选中路径同构）。
            root.selectCanvasItem(proxy, "selected widget " + displayLabel)
            // #1177 U2 + 阶段 D：上报当前选中对象的稳定身份与可绑属性，供 bindings 绑定到同一 objectId。
            root.objectIdentitySelected(stableId, bindingTargets, displayLabel)
        } else {
            root.selectedItem = null
            root.objectIdentitySelected("", [], "")
        }
    }
    function renameSelectedWidget(newLabel) {
        if (selectedWidgetIndex < 0 || !newLabel) return
        const next = canvasWidgets.slice()
        next[selectedWidgetIndex] = Object.assign({}, next[selectedWidgetIndex], { label: newLabel })
        if (!root.commitCanvasEdit(next)) return
        applyWidgetSelection()
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
    }
    function removeSelectedWidget() {
        if (selectedWidgetIndex < 0) return
        const next = canvasWidgets.slice()
        next.splice(selectedWidgetIndex, 1)
        if (!root.commitCanvasEdit(next)) return
        root.clearWidgetSelection()
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
    }
    function duplicateSelectedWidget() {
        if (selectedWidgetIndex < 0) return
        const w = canvasWidgets[selectedWidgetIndex]
        const next = canvasWidgets.slice()
        const copy = Object.assign({}, w, { id: root.nextUniqueWidgetId(), x: w.x + 24, y: w.y + 24 })
        next.push(copy)
        if (!root.commitCanvasEdit(next)) return
        root.setWidgetSelection([copy.id], false)
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
            root.shellRoot.guideDuplicatedWidget(copy.id)
        }
    }
    function updateWidgetPos(index, x, y) {
        if (index < 0 || index >= canvasWidgets.length) return false
        // #1177 GUI 打磨：落盘位置吸附到网格，与拖拽对齐辅助一致。
        const gx = Math.round(x / root.canvasGridSize) * root.canvasGridSize
        const gy = Math.round(y / root.canvasGridSize) * root.canvasGridSize
        const cur = root.canvasWidgets[index]
        // 位置未变化（点击/多选误触发）时不产生变更，也不压栈，避免污染撤销历史。
        if (cur && cur.x === gx && cur.y === gy) return false
        const next = canvasWidgets.slice()
        next[index] = Object.assign({}, next[index], { x: gx, y: gy })
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true   // #1177 P0-B Task1：移动标记未保存
            // 试用 F-07：拖动提交后检查器几何必须即时同步，否则画布浮层与检查器坐标矛盾。
            root.shellRoot.inspectorRevision += 1
        }
        return true
    }
    // 一次手势提交几何（位置+尺寸）：只压一次撤销栈，避免拖动手柄产生两条历史。
    function applyWidgetGeometry(index, x, y, w, h) {
        if (index < 0 || index >= canvasWidgets.length) return false
        const gx = Math.round(x / root.canvasGridSize) * root.canvasGridSize
        const gy = Math.round(y / root.canvasGridSize) * root.canvasGridSize
        const gw = Math.max(24, Math.round(w))
        const gh = Math.max(16, Math.round(h))
        const cur = root.canvasWidgets[index]
        if (cur && cur.x === gx && cur.y === gy && cur.w === gw && cur.h === gh) return false
        const next = canvasWidgets.slice()
        next[index] = Object.assign({}, next[index], { x: gx, y: gy, w: gw, h: gh })
        if (!root.commitCanvasEdit(next)) return false
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true
            root.shellRoot.inspectorRevision += 1   // 试用 F-07：缩放提交后检查器几何同步
        }
        return true
    }

    // #1177 P0-B Task1：缩放（尺寸变更）标记未保存。
    function resizeWidget(index, w, h) {
        if (index < 0 || index >= canvasWidgets.length) return
        const next = canvasWidgets.slice()
        next[index] = Object.assign({}, next[index], { w: w, h: h })
        if (!root.commitCanvasEdit(next)) return
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true
            root.shellRoot.inspectorRevision += 1   // 试用 F-07：检查器几何同步
        }
    }
    // #1177 P0-B Task1：属性修改标记未保存（tags/属性面板经此写入，避免直接改 canvasWidgets 漏标 dirty）。
    function updateWidgetProperties(index, props) {
        if (index < 0 || index >= canvasWidgets.length) return
        const next = canvasWidgets.slice()
        const merged = Object.assign({}, next[index].componentProperties || {}, props || {})
        next[index] = Object.assign({}, next[index], { componentProperties: merged })
        if (!root.commitCanvasEdit(next)) return
        if (root.shellRoot) root.shellRoot.projectDirty = true
    }
    // #1177 展示闭环：右侧检查器改颜色（非资产 mock 图元的填充色），立即重绘并标记未保存。
    function setWidgetColor(index, color) {
        if (index < 0 || index >= canvasWidgets.length) return
        const next = canvasWidgets.slice()
        next[index] = Object.assign({}, next[index], { color: String(color) })
        if (!root.commitCanvasEdit(next)) return
        if (root.shellRoot) root.shellRoot.projectDirty = true
    }
    // #1177 工作台：统计画布上已真正加载（Loader.Ready）的工业构件数，用于无头回归断言
    // 「真实组件渲染而非 fallback 占位矩形」；不参与产品逻辑。
    function industrialHostStats() {
        let total = 0, ready = 0
        for (let i = 0; i < widgetRepeater.count; ++i) {
            const item = widgetRepeater.itemAt(i)
            if (!item) continue
            const ds = item.data
            if (!ds) continue
            for (let k = 0; k < ds.length; ++k) {
                const h = ds[k]
                if (!h || h.objectName !== "industrialComponentHost") continue
                ++total
                if (h.ready) ++ready
            }
        }
        return { total: total, ready: ready }
    }
    // #1177 P0-B Task1：Binding 修改标记未保存。
    function updateWidgetBindings(index, bindings) {
        if (index < 0 || index >= canvasWidgets.length) return
        const next = canvasWidgets.slice()
        next[index] = Object.assign({}, next[index], { bindingModels: bindings || [] })
        if (!root.commitCanvasEdit(next)) return
        if (root.shellRoot) root.shellRoot.projectDirty = true
    }
    function bringToFront() {
        if (selectedWidgetIndex < 0) return
        const stableId = canvasWidgets[selectedWidgetIndex].id
        const next = canvasWidgets.slice()
        const w = next.splice(selectedWidgetIndex, 1)[0]
        next.push(w)
        if (!root.commitCanvasEdit(next)) return
        root.setWidgetSelection([stableId], false)
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
    }
    function sendToBack() {
        if (selectedWidgetIndex < 0) return
        const stableId = canvasWidgets[selectedWidgetIndex].id
        const next = canvasWidgets.slice()
        const w = next.splice(selectedWidgetIndex, 1)[0]
        next.unshift(w)
        if (!root.commitCanvasEdit(next)) return
        root.setWidgetSelection([stableId], false)
        if (root.shellRoot) root.shellRoot.projectDirty = true   // #1177 P0-B：画布变更标记未保存
    }
    function autoFitOnce() {
        if (root._initialFitDone || !canvasViewport || canvasViewport.width < 100) return
        // 首次载入即完成一次 fit 语义；空白页不缩放但也不再等待内容触发，
        // 否则首次放置图元会让视图突然从 100% 跳到自适应比例，图元落点偏离点击位置。
        root._initialFitDone = true
        if (!root.pageModel || root.pageModel.length === 0) return
        Qt.callLater(root.refitIfNeeded)
    }
    function fitCanvas() {
        const vw = canvasViewport.width - canvasRulerSize
        const vh = canvasViewport.height - canvasRulerSize
        if (vw <= 16 || vh <= 16 || currentPageWidth <= 0 || currentPageHeight <= 0) return false
        const ratio = Math.min((vw - 16) / currentPageWidth, (vh - 16) / currentPageHeight)
        const zoom = Math.min(300, Math.floor(ratio * 100))
        if (zoom < 1) return false
        root.fitMode = true
        canvasZoom = zoom
        canvasPanX = 0
        canvasPanY = 0
        return true
    }
    function refitIfNeeded() { if (root.fitMode) root.fitCanvas() }
    function viewportChanged() {
        if (!root._initialFitDone) root.autoFitOnce()
        else if (root.fitMode) Qt.callLater(root.refitIfNeeded)
    }
    function manualZoom(delta) {
        root.fitMode = false
        canvasZoom = Math.max(1, Math.min(300, canvasZoom + delta))
    }
    function resetCanvas() {
        root.fitMode = false
        canvasZoom = 100
        canvasPanX = 0
        canvasPanY = 0
    }
    // #1177 U3：保存/载入结果反馈（成功/IO 失败/无权限），避免静默保存。
    property bool statusVisible: false
    property bool statusIsError: false
    property string statusText: ""
    function showStatus(msg, error) {
        // Rejected edits must be visibly distinct from successful actions.
        // Do not report an invalid component, missing project or asset as a
        // neutral completion merely because its message lacks the word 失败.
        const text = String(msg || "")
        root.statusIsError = (error === undefined)
            ? /失败|无法|拒绝|请先|错误|不存在|无效/.test(text)
            : !!error
        root.statusText = text
        root.statusVisible = true
        statusTimer.restart()
    }
    // #1177 ENG-P0：绑定合并逻辑统一在 HyDesignerShell.mergeBindingsForSave（根级），
    // 供画布保存（buildItemsFromCanvas）与主工具栏保存（saveActivePage 跨页合并）共用，
    // 支持新增/修改/解除三态并保留 id/transform/options/未知扩展/类型默认优先级。
    // #1177 P0-B/#3：把当前画布 widgets 序列化为工程页面 items（与 load 映射对应）。
    // 不发明 page.id：保存时由调用方按当前编辑的真实工程页面 id 包裹。
    function buildItemsFromCanvas() {
        return root.projectItemsForWidgets(root.canvasWidgets)
    }
    function projectItemsForWidgets(widgets) {
        // 画布内部模型使用 w/h/componentProperties；写入 canonical 工程文档时映射回
        // width/height/properties（与 load 边界对称）。
        // #1177 ENG-P0：用户绑定编辑投影位于 Shell（root.shellRoot.objectBindings），由 Shell 的
        // mergeBindingsForSave 统一合并；画布自身的 objectBindings 仅承载载入态，不能替代。
        const shell = root.shellRoot
        const obSrc = (shell && shell.objectBindings) ? shell.objectBindings : root.objectBindings
        const mergeFn = (shell && typeof shell.mergeBindingsForSave === "function")
            ? shell.mergeBindingsForSave : null
        return widgets.map(function (w) {
            const unique = !shell || typeof shell.bindingOverlayIdentityUnique !== "function"
                || shell.bindingOverlayIdentityUnique(w.id)
            const merged = mergeFn && unique ? mergeFn(w, obSrc) : (w.bindingModels || [])
            const item = {
                id: w.id, type: w.type, label: w.label, x: w.x, y: w.y,
                width: w.w, height: w.h,
                color: w.color,
                fromAssetCatalog: !!w.fromAssetCatalog,
                designerEntryUri: w.designerEntryUri || "",
                runtimeEntryUri: w.runtimeEntryUri || "",
                assetId: w.assetId || "",
                componentType: w.componentType || "",
                // Round-trip the component version pinning contract. mapItems()
                // reads these fields and insert/pin operations update them;
                // omitting them here silently resets inherit=false on reopen.
                sourceVersion: w.sourceVersion || "",
                assetSource: w.assetSource || "",
                inherit: w.inherit !== false,
                kitId: w.kitId || "",
                groupId: w.groupId || "",
                connections: w.connections || [],
                objectRef: w.objectRef || "",
                objectName: w.objectName || "",
                objectTypeId: w.objectTypeId || "",
                memberRefs: w.memberRefs || [],
                properties: w.componentProperties || {},
                bindingModels: merged,
                loadedBoundTps: w.loadedBoundTps
            }
            // #1177 ENG-P0/Fix-B：始终把 bindings 经壳写入的编辑投影 objectBindings 作为简单 bindings 落盘
            // （含空数组）。若仅在非空时写，解绑(空投影)时 canonical 陈旧 bindings 会被 C++ 折回 bindingModels，
            // 导致解绑复活。与 C++ foldItemSimpleBindingsIntoBindingModels 对称。
            const rawOb = !unique ? (w.loadedSimpleBindings || []) : ((obSrc && obSrc[w.id]) ? obSrc[w.id] : [])
            const ob = Array.isArray(rawOb) ? rawOb : [rawOb]
            item.bindings = ob
            // #1177 P0-B Task3：回放 item 级未知扩展字段（首次保存无基线时保真）。
            const unkn = w.unknown || {}
            for (const k in unkn) item[k] = unkn[k]
            return item
        })
    }
    function saveCanvasLayout() {
        // #1177 #6：保存到「被打开/编辑的真实文件」优先（projectSourcePath），
        // 避免「从 A 打开、向 AppData 的 B 保存」造成的工程身份错乱。
        const savePath = (root.projectSourcePath && root.projectSourcePath.length > 0)
            ? root.projectSourcePath
            : root.canvasProjectPath
        if (!projectDocumentController || !savePath) {
            root.showStatus("保存失败：无工程会话或路径")
            return
        }
        // All real shell saves enumerate the same live authoritative pages as
        // validation. A canvas-only save must not omit cross-page binding edits.
        if (root.shellRoot && projectDocumentController.hasEditingSession
                && typeof root.shellRoot.commitProject === "function") {
            const ok = root.shellRoot.commitProject(savePath)
            if (ok) {
                const project = (projectDocumentController.editingDocument || {}).project || {}
                root._loadedPages = root.readList(project.pages, "pages").value
                root.lastCanvasWidgets = root.canvasWidgets
                root.shellRoot.lastCanvasWidgets = root.canvasWidgets
            }
            return ok
        }
        const items = buildItemsFromCanvas()
        const curIdx = (root.currentPageIndex >= 0 && root.currentPageIndex < root._loadedPages.length)
            ? root.currentPageIndex : 0
        // #1177 P0-B Task3：保存**全部**真实工程页面——当前页用画布编辑结果，其它页原样保留
        // （含其 items 与未知字段），避免多页面工程保存/切换时丢失其它页面。
        const allPages = []
        for (let pi = 0; pi < root._loadedPages.length; ++pi) {
            const pg = root._loadedPages[pi] || {}
            if (pi === curIdx) {
                const pageId = pg.id || (root.pageModel[pi] ? root.pageModel[pi].templateName : "") || projectId
                const pageTitle = pg.title || (root.pageModel[pi] ? root.pageModel[pi].pageName : "") || "画面编辑器"
                // Preserve permitted opaque page-level extension fields on
                // the EDITED page as well. Rebuilding only id/title/items
                // previously lost its metadata after an ordinary canvas save.
                allPages.push(Object.assign({}, pg, {
                    id: pageId, title: pageTitle, items: items
                }))
            } else {
                allPages.push(pg)   // 其它页面原样保留（含未知字段与 items）
            }
        }
        // 新建工程尚无任何页面：保存时建立默认首页面，使添加的组件可落盘恢复。
        if (allPages.length === 0) {
            allPages.push({ id: "page-1", title: (projectName && projectName.length > 0) ? projectName : "画面编辑器", items: items })
        }
        const document = {
            project: {
                projectId: projectId,
                name: (projectName && projectName.length > 0) ? projectName : "Designer工程",
                pages: allPages
            }
        }
        // 权威路径下点位由 addEditingTag 写入 Controller，保存补丁不接受 tags 整表回写。
        // 仅无编辑会话的旧宿主/测试替身回退路径才需要 QML 投影携带 tags，
        // 以维持 saveProject 既有契约（该投影不参与权威路径）。
        // 项目级 presentation 事实须与画布页同批提交，否则画布激活时的保存会绕过
        // shell.commitProject 而丢失编辑。由 shell 持有权威值，画布只按条件转交、
        // 不另建事实源：target 仅在工程已有值或用户显式选择过（explicit）时才携带，
        // 显示默认值不得向旧工程发明新事实。
        if (root.shellRoot && root.shellRoot.projectTargetExplicit)
            document.project.target = root.shellRoot.projectTarget
        // Theme 同批转交：仅在用户明确编辑过且旧工程 theme 形态可编辑时携带；
        // 未编辑或历史字符串/数组主题不得被无关保存改写。
        if (root.shellRoot && root.shellRoot.projectThemeEdited && root.shellRoot.projectThemeEditable
                && typeof root.shellRoot.projectThemeIndex === "number") {
            document.project.theme = { designerThemeIndex: root.shellRoot.projectThemeIndex }
            document.project.themeEdited = true   // 瞬态用户意图标记，不写入 canonical
        }
        // #1177 组态编辑：C++ 权威可用时，QML 只把独有编辑投影（尤其 objectBindings
        // 合并结果）作为受控补丁按 pageId/objectId 合并进权威，再由权威直接落盘；
        // 绝不用 QML 旧快照整份替换权威。旧宿主/测试替身回退既有契约。
        const ctrl = projectDocumentController
        // 新建工程等尚无编辑会话的路径没有 C++ 权威可合并，回退既有 saveProject 契约；
        // 有会话时一律走「受控补丁 + 权威落盘」，不允许 QML 旧快照整份替换。
        const hasAuthority = ctrl.hasEditingSession
                && (typeof ctrl.applyUiProjectionPatch === "function")
                && (typeof ctrl.saveEditingProject === "function")
        const rev = (typeof ctrl.editingRevision === "number") ? ctrl.editingRevision : -1
        if (!hasAuthority && root.shellRoot && root.shellRoot.projectTags !== undefined)
            document.project.tags = root.shellRoot.projectTags
        const ok = hasAuthority
                ? (ctrl.applyUiProjectionPatch(document, rev) && ctrl.saveEditingProject(savePath))
                : ctrl.saveProject(savePath, document)
        if (ok) {
            // #1177 P0-B Task1：画布保存成功即清除工程未保存标记（无论是否经 Shell 转发）。
            if (root.shellRoot) {
                root.shellRoot.projectDirty = false
                root.shellRoot.projectThemeEdited = false
                if (typeof root.shellRoot.refreshProjectMetadata === "function")
                    root.shellRoot.refreshProjectMetadata(projectDocumentController.editingDocument)
            }
            // 同步缓存，使页面切换/重开从缓存读回一致内容（仅更新当前页）。
            const pageId = (root._loadedPages[curIdx] && root._loadedPages[curIdx].id)
                ? root._loadedPages[curIdx].id : (root.pageModel[curIdx] ? root.pageModel[curIdx].templateName : "") || projectId
            const pageTitle = (root._loadedPages[curIdx] && root._loadedPages[curIdx].title)
                ? root._loadedPages[curIdx].title : (root.pageModel[curIdx] ? root.pageModel[curIdx].pageName : "") || "画面编辑器"
            root._loadedPages[curIdx] = Object.assign({}, (root._loadedPages[curIdx] || {}), { id: pageId, title: pageTitle, items: items })
            // #1177 ENG-P0/Fix-D：同步已合并的当前页到壳缓存，供跨页保存复用。
            if (root.shellRoot) {
                const sp = (root.shellRoot._loadedPages || []).slice()
                sp[curIdx] = Object.assign({}, (sp[curIdx] || {}), { id: pageId, title: pageTitle, items: items })
                root.shellRoot._loadedPages = sp
                root.shellRoot._loadedPagesProjectId = projectId
            }
            root.lastCanvasWidgets = canvasWidgets
            if (root.shellRoot) root.shellRoot.lastCanvasWidgets = canvasWidgets
            root.showStatus("已保存：" + savePath)
        }
        else {
            const le = projectDocumentController.lastError
            const detail = (typeof le === "function") ? le.call(projectDocumentController) : le
            root.showStatus("保存失败：" + (detail ? detail : "IO/权限错误"))
        }
        return ok   // #1177 P0-B Task1：返回保存结果，供 Shell 清除 projectDirty
    }
    // #1177 P0-B/#3：把工程的 widget 数组映射为画布可编辑对象（与 save 映射对应）。
    // 注意：C++ 经 QVariantMap/QVariantList 投影到 QML 的嵌套集合可能是原生 JS Array，
    // 也可能是 QJSValue 类数组（有 length、可索引，但 Array.isArray 为 false）。本助手统一
    // 把它们转为原生数组，并区分「缺失 / 合法空 / 合法非空 / 类型错误」四种情况，避免：
    //  - 把有效 QJSValue 类数组误判为非数组（旧 Array.isArray 缺陷）；
    //  - 把错误字段类型静默当成空集合。
    // 返回 { present: 字段是否出现, valid: 是否为合法数组（含空）, value: 归一化后的原生数组 }。
    function readList(x, fieldName) {
        if (x === undefined || x === null) return { present: false, valid: true, value: [] }   // 缺失字段
        if (typeof x === "object" && typeof x.length === "number") {
            const out = []
            for (let i = 0; i < x.length; ++i) out.push(x[i])
            return { present: true, valid: true, value: out }                                   // 合法（空或非空）
        }
        console.warn("readList: 字段 " + (fieldName || "?") + " 不是数组（类型错误），已忽略")
        return { present: true, valid: false, value: [] }                                        // 错误字段类型
    }
    // #3073 R2 BLOCKER 3：canvas 预览实际使用的合并（用户绑定优先于类型默认/实例基线）。
    // delegate 与 C++ 测试共用这一份逻辑，避免「测试另算一套」的假证据。
    function previewBindingModels(widget) {
        const base = (widget.bindingModels || []).map(function (b) {
            return { sourceRef: b.sourceRef, targetProperty: b.targetProperty,
                     sourcePath: b.sourcePath, options: b.options, id: b.id }
        })
        // bindings 用户编辑投影的权威在 Shell；画布属性只是其绑定投影。
        const bindingsStore = (root.shellRoot && root.shellRoot.objectBindings)
            ? root.shellRoot.objectBindings : root.objectBindings
        const unique = !root.shellRoot || typeof root.shellRoot.bindingOverlayIdentityUnique !== "function"
            || root.shellRoot.bindingOverlayIdentityUnique(widget.id)
        const ob = !unique ? (widget.loadedSimpleBindings || [])
            : ((bindingsStore && bindingsStore[widget.id]) ? bindingsStore[widget.id] : [])
        const user = ob.map(function (b) {
            return { sourceRef: b.sourceRef, targetProperty: b.targetProperty,
                     sourcePath: b.sourcePath, fallbackValue: b.fallbackValue }
        })
        const seen = {}
        const out = []
        for (const m of user.concat(base)) {
            if (!m.targetProperty || seen[m.targetProperty]) continue
            seen[m.targetProperty] = true
            out.push(m)
        }
        return out
    }
    // 供 C++ 无头测试读取「真实画布 widget 的预览合并结果」（JSON 字符串）。
    function previewBindingModelsForJson(oid) {
        const ws = root.canvasWidgets
        for (let i = 0; i < ws.length; ++i) {
            if (ws[i] && ws[i].id === oid) return JSON.stringify(root.previewBindingModels(ws[i]))
        }
        return "[]"
    }

    // #1177 工作台：按资产目录把 item 的 assetId/type 解析为真实 designerEntryUri/runtimeEntryUri。
    // 参考泵 .hy 仅携带 assetId/type、不含 designerEntryUri，必须在此解析，否则 HyComponentHost
    // 收到空 URI 退化为占位矩形。目录未随附时回退到 resources.qrc 中真实存在的工业预览/运行态 QML。
    function isProjectComponent(w) {
        const source = String(w.assetSource || "")
        if (source === "project") return true
        if (source === "installed") return false
        // 历史实例没有来源字段：若工程内用户类型存在同 id/version，按工程内类型处理，
        // 不误套安装资产的锁定语义。
        if (typeof projectDocumentController === "undefined"
                || !projectDocumentController || !projectDocumentController.userComponentCatalog) return false
        const user = (projectDocumentController.userComponentCatalog().components) || []
        for (let i = 0; i < user.length; ++i) {
            const c = user[i] || {}
            if (String(c.id || "") === String(w.assetId || "")
                    && String(c.version || "") === String(w.sourceVersion || "")) return true
        }
        return false
    }
    function clearAssetDiagnostic(w) {
        const key = String(w.id || w.assetId || "")
        root.assetResolutionDiagnostics = (root.assetResolutionDiagnostics || []).filter(function (d) {
            return String(d.widgetId || "") !== key
        })
    }
    function recordAssetDiagnostic(w, message) {
        root.lastAssetResolutionError = message
        const key = String(w.id || w.assetId || "")
        const next = (root.assetResolutionDiagnostics || []).filter(function (d) {
            return String(d.widgetId || "") !== key
        })
        next.push({ widgetId: key, message: message })
        root.assetResolutionDiagnostics = next
    }
    // New immutable modern assets also use this diagnostic surface, but do
    // not invalidate the assetEntry binding by reassigning identical facts.
    function syncModernAssetDiagnostic(w, message) {
        const key = String(w.id || w.assetId || "")
        const current = root.assetResolutionDiagnostics || []
        const matches = current.filter(d => String(d.widgetId || "") === key)
        if (!message && matches.length === 0) return
        if (message && matches.length === 1 && matches[0].message === message) return
        const next = current.filter(d => String(d.widgetId || "") !== key)
        if (message) {
            if (root.lastAssetResolutionError !== message) root.lastAssetResolutionError = message
            next.push({widgetId: key, message: message})
        }
        root.assetResolutionDiagnostics = next
    }
    // 唯一解析结果：渲染入口、默认绑定继承与诊断都从这里取，不再按 type/首个 ID 另取定义。
    function resolveAssetInstance(w) {
        const empty = { designer: w.designerEntryUri || "", runtime: w.runtimeEntryUri || "",
                        isAsset: !!w.fromAssetCatalog, assetId: w.assetId || "",
                        componentType: w.componentType || "",
                        component: null, version: String(w.sourceVersion || ""), error: "" }
        const sourceVersion = String(w.sourceVersion || "")
        const modern = ModernPresentation.identity(w.type || w.componentType, w.assetId)
        if (modern) {
            const catalog = typeof projectDocumentController !== "undefined" && projectDocumentController
                ? projectDocumentController.assetCatalog() : ({})
            const candidates = (catalog.components || []).filter(c => String(c.id || "") === modern.id && String(c.version || "") === modern.version)
            if (ModernPresentation.designItemMatches(modern, w) && candidates.length === 1
                    && ModernPresentation.definitionMatches(modern, candidates[0])) {
                root.syncModernAssetDiagnostic(w, "")
                return { designer: modern.designer, runtime: modern.runtime, isAsset: true,
                    assetId: modern.id, componentType: modern.type, resolvedVersion: modern.version,
                    component: candidates[0], version: modern.version, error: "" }
            }
            const reason = "新工业表现图元身份/版本不一致或缺少已验证资产，禁止回退"
            root.syncModernAssetDiagnostic(w, reason)
            return Object.assign({}, empty, { designer: "", runtime: "", isAsset: true, component: null, error: reason })
        }
        if (w.fromAssetCatalog === true && sourceVersion.length > 0
                && !root.isProjectComponent(w)) {
            // 安装/外部锁定资产按 assetId + sourceVersion 精确解析；工程内用户类型
            // 仍走既有继承/冻结流程，不套此锁定语义。ID 或 version 歧义不得回退 type。
            if (typeof projectDocumentController !== "undefined"
                    && projectDocumentController && projectDocumentController.assetCatalog) {
                const comps = (projectDocumentController.assetCatalog().components) || []
                const matches = comps.filter(function (c) {
                    return c && String(c.id || "") === String(w.assetId || "")
                        && String(c.version || "") === sourceVersion
                })
                if (matches.length === 1 && matches[0].designerEntryUri && matches[0].runtimeEntryUri) {
                    const c = matches[0]
                    root.clearAssetDiagnostic(w)
                    return { designer: String(c.designerEntryUri),
                             runtime: String(c.runtimeEntryUri),
                             isAsset: true, assetId: String(c.id || ""),
                             componentType: String(c.type || ""),
                             resolvedVersion: sourceVersion,
                             component: c, version: sourceVersion, error: "" }
                }
                const reason = matches.length === 0
                    ? ("资产 " + String(w.assetId || "") + " 版本 " + sourceVersion + " 不可解析")
                    : (matches.length > 1
                        ? ("资产 " + String(w.assetId || "") + " 版本 " + sourceVersion + " 存在歧义")
                        : ("资产 " + String(w.assetId || "") + " 版本 " + sourceVersion + " 缺少 designer/runtime 入口"))
                root.recordAssetDiagnostic(w, reason)
                return { designer: "", runtime: "", isAsset: true,
                         assetId: empty.assetId, componentType: empty.componentType,
                         component: null, version: sourceVersion, error: reason }
            }
            const reason = "资产目录不可用，无法解析 " + String(w.assetId || "")
                + " 版本 " + sourceVersion
            root.recordAssetDiagnostic(w, reason)
            return { designer: "", runtime: "", isAsset: true,
                     assetId: empty.assetId, componentType: empty.componentType,
                     component: null, version: sourceVersion, error: reason }
        }
        if (root.isProjectComponent(w) && sourceVersion.length > 0
                && typeof projectDocumentController !== "undefined"
                && projectDocumentController && projectDocumentController.userComponentCatalog) {
            // 工程内用户类型只从本工程目录按 id+version 精确解析，不借用安装目录。
            const user = (projectDocumentController.userComponentCatalog().components) || []
            const matches = user.filter(function (c) {
                return c && String(c.id || "") === String(w.assetId || "")
                    && String(c.version || "") === sourceVersion
            })
            if (matches.length === 1) {
                const c = matches[0]
                root.clearAssetDiagnostic(w)
                return { designer: String(c.designerEntryUri || empty.designer),
                         runtime: String(c.runtimeEntryUri || empty.runtime),
                         isAsset: true, assetId: String(c.id || w.assetId || ""),
                         componentType: String(c.type || w.componentType || ""),
                         resolvedVersion: sourceVersion,
                         component: c, version: sourceVersion, error: "" }
            }
            if (matches.length > 1) {
                const reason = "工程内组件 " + String(w.assetId || "") + " 版本 "
                    + sourceVersion + " 存在歧义"
                root.recordAssetDiagnostic(w, reason)
                return Object.assign({}, empty, { component: null, error: reason })
            }
        }
        if (empty.designer.length > 0) {
            empty.isAsset = true
            return empty
        }
        if (typeof projectDocumentController !== "undefined"
                && projectDocumentController && projectDocumentController.assetCatalog) {
            const comps = (projectDocumentController.assetCatalog().components) || []
            for (let i = 0; i < comps.length; ++i) {
                const c = comps[i] || {}
                const hit = (w.assetId && (c.id === w.assetId || c.type === w.assetId))
                         || (w.type && c.type === w.type)
                if (!hit) continue
                // #1177 C6：目录命中但入口为空时不得返回空 URI（会退化成白卡），
                // 继续走随程序提供的 Preview QML 内置回退。
                if (c.designerEntryUri && String(c.designerEntryUri).length > 0)
                    return { designer: String(c.designerEntryUri),
                             runtime: c.runtimeEntryUri || empty.runtime,
                             isAsset: true, assetId: c.id || w.assetId || "",
                             componentType: c.type || w.type || "" }
                break
            }
        }
        // #1177 C6：按 assetId / type 覆盖全部随程序提供的 7 类工业图元。
        // 不依赖离线资产包在 dev 构建下能否定位；只补渲染入口，不新增工程事实源。
        const builtin = {
            "component.industrial.pump": "IndustrialPump",
            "component.industrial.metric-card": "IndustrialMetricCard",
            "component.industrial.status-light": "IndustrialStatusLight",
            "component.industrial.labeled-value": "IndustrialLabeledValue",
            "component.industrial.tank": "IndustrialTank",
            "component.industrial.valve": "IndustrialValve",
            "component.industrial.pipe": "IndustrialPipe",
            IndustrialPump: "IndustrialPump",
            IndustrialMetricCard: "IndustrialMetricCard",
            IndustrialStatusLight: "IndustrialStatusLight",
            IndustrialLabeledValue: "IndustrialLabeledValue",
            IndustrialTank: "IndustrialTank",
            IndustrialValve: "IndustrialValve",
            IndustrialPipe: "IndustrialPipe"
        }
        const kind = builtin[String(w.assetId || "")] || builtin[String(w.type || "")]
        if (!kind) return empty
        // 本仓 QML 类型统一带 Hy 前缀（见命名规约），'kind' 仍是资产语义名，
        // 只在此处拼接资源 URL，避免把前缀泄漏进 componentType 的匹配语义。
        return { designer: "qrc:/huayan/designer/components/Hy" + kind + "Preview.qml",
                 runtime: "qrc:/huayan/runtime/components/Hy" + kind + "Runtime.qml",
                 isAsset: true, assetId: w.assetId || "", componentType: kind }
    }
    function resolveAssetEntry(w) {
        const r = root.resolveAssetInstance(w)
        return { designer: String(r.designer || ""), runtime: String(r.runtime || ""),
                 isAsset: !!r.isAsset, assetId: String(r.assetId || ""),
                 componentType: String(r.componentType || ""),
                 resolvedVersion: String(r.version || ""), error: String(r.error || "") }
    }
    function mapItems(arr) {
        const res = readList(arr, "items")
        if (!res.valid) return []   // 类型错误：保持空，并由调用方给出明确错误
        return res.value.map(function (w) {
            const t = _widgetTypes.find(function (tt) { return tt.type === w.type }) || _widgetTypes[0]
            // 资产入口解析：仅用于解析真实 designerEntryUri/runtimeEntryUri（渲染所需）；
            // fromAssetCatalog / assetId / componentType 仍取原 item 字段，避免把非资产实例误判为资产
            // 实例而触发绑定重继承（会丢失 options.fallback 等用户编辑）。
            const asset = (typeof root.resolveAssetInstance === "function") ? root.resolveAssetInstance(w)
                                                                         : { designer: w.designerEntryUri || "", runtime: w.runtimeEntryUri || "",
                                                                             isAsset: !!w.fromAssetCatalog, assetId: w.assetId || "",
                                                                             componentType: w.componentType || "", component: null,
                                                                             version: w.sourceVersion || "", error: "" }
            // #1177 P0-B Task3：搬运 item 级未知扩展字段，首次保存（无 canonical 基线）时也不丢。
            const knownItemKeys = ["id","type","label","x","y","width","height","properties","color",
                "bindingModels","fromAssetCatalog","designerEntryUri","runtimeEntryUri",
                "assetId","componentType","sourceVersion","assetSource","inherit","bindings",
                "kitId","groupId","objectRef","objectName","objectTypeId","memberRefs","connections"]
            const unkn = {}
            for (const k in w) { if (knownItemKeys.indexOf(k) < 0) unkn[k] = w[k] }
            // #1177 U2：把每个 widget 的绑定恢复进共享 objectBindings（按 objectId 索引），
            // 并记录载入时即属用户绑定的 targetProperty 集合，供保存时识别「解除」操作。
            const loadedBindings = readList(w.bindings, "bindings")
            // #1177 ENG-P0：loadedBoundTps 标识「载入时即属用户编辑投影(objectBindings)的绑定 tp」，
            // 供保存识别「解除」——仅统计 w.bindings（bindings 编辑投影恢复项），不统计 w.bindingModels
            // （非资产 widget 的 bindingModels 含历史正式绑定，误计入会导致未编辑的既有绑定被当作可解除项删除）。
            const loadedTps = loadedBindings.valid
                ? loadedBindings.value.filter(function (x) { return x && x.targetProperty }).map(function (x) { return x.targetProperty })
                : []
            // #1177 P0-4/ClosedLoop：载入态恢复时仅在尚无内存编辑投影（undefined）时才用载入绑定初始化；
            // 避免画布异步（重新）载完之后把用户已做的绑定编辑（objectBindings）覆盖掉。新建/打开工程时
            // shell._doOpen 已先把 objectBindings 清空为 {}，故真正的工程载入不会因此漏载。
            const unique = !root.shellRoot || typeof root.shellRoot.bindingOverlayIdentityUnique !== "function"
                || root.shellRoot.bindingOverlayIdentityUnique(w.id)
            if (unique && root.objectBindings && root.objectBindings[w.id] === undefined)
                root.objectBindings[w.id] = loadedBindings.valid ? loadedBindings.value : []
            // #1177 模型驱动复用：资产实例在重载时默认按当前 catalog 类型默认重新继承 bindingModels，
            // 使"类型变更"能传播到所有实例；若该实例被「冻结」（inherit===false）则保留落位快照。
            const bm = readList(w.bindingModels, "bindingModels")
            let effBindings = bm.valid ? bm.value : []
            // 默认绑定只从同一份精确解析结果补齐；歧义、缺入口、跨版本或不存在的
            // 定义一律不加默认绑定，也不从另一目录借定义。显式升级走独立入口。
            let currentVersion = String(asset.version || w.sourceVersion || "")
            if (w.fromAssetCatalog && w.inherit !== false && asset.component
                    && !asset.error && typeof projectDocumentController !== "undefined"
                    && projectDocumentController && projectDocumentController.materializeComponentInstance) {
                const eff = projectDocumentController.materializeComponentInstance(
                    asset.component.defaultProperties || {}, asset.component.bindingModels || [], {}, [])
                const defaults = readList(eff.bindingModels, "catalogBindingModels").value
                // 实例数组原样保序保留；类型默认只补完全缺失的 targetProperty，
                // 并补齐稳定 id/sourceType/sourcePath/enabled。
                const seenTp = {}
                const merged = []
                for (let k = 0; k < effBindings.length; ++k) {
                    const m = effBindings[k]
                    if (m && m.targetProperty) seenTp[m.targetProperty] = true
                    merged.push(m)
                }
                for (let k = 0; k < defaults.length; ++k) {
                    const d = defaults[k]
                    if (!d || !d.targetProperty || seenTp[d.targetProperty]) continue
                    seenTp[d.targetProperty] = true
                    merged.push({
                        id: w.id + "-default-binding-" + d.targetProperty,
                        sourceType: "tag",
                        sourceRef: d.sourceRef,
                        sourcePath: "value",
                        targetProperty: d.targetProperty,
                        enabled: true
                    })
                }
                effBindings = merged
            }
            // 画布内部模型固定使用 w/h/componentProperties（渲染与本地编辑一致），
            // 而在工程 canonical 文档中尺寸/属性分别命名为 width/height/properties，此处做边界映射。
            // 仅用于界面显示：样例资产常在 properties.title 里存名称、label 为空。
            // 不写回工程，避免把显示名污染进 canonical label 字段。
            // 名称优先级：canonical label → properties.title → properties.label → 未命名。
            // 样例里标签数值/状态灯把可读名放在 properties.label，早期实现漏掉这一级，
            // 导致三个图元在检查器与画布都显示「未命名图元」。
            const props = w.properties || {}
            const displayName = (w.label !== undefined && w.label !== null && String(w.label).length > 0)
                ? String(w.label)
                : ((props.title !== undefined && props.title !== null && String(props.title).length > 0)
                    ? String(props.title)
                    : ((props.label !== undefined && props.label !== null && String(props.label).length > 0)
                        ? String(props.label) : "未命名图元"))
            return {
                id: w.id, type: w.type, label: w.label, displayLabel: displayName,
                x: w.x, y: w.y, w: w.width, h: w.height,
                color: (typeof w.color === "string" && w.color.length > 0) ? w.color
                                                                  : (t ? t.color : tokens.pageSurfaceRaised),
                fromAssetCatalog: !!w.fromAssetCatalog,
                designerEntryUri: asset.designer,
                runtimeEntryUri: asset.runtime,
                assetId: w.assetId || "",
                componentType: w.componentType || "",
                sourceVersion: currentVersion,
                assetSource: w.assetSource || "",
                inherit: (w.inherit !== undefined ? w.inherit : true),
                componentProperties: w.properties || {},
                bindableProperties: w.bindableProperties || [],
                bindingModels: effBindings,
                // 基线与有效视图必须是两个独立数组：同一引用会让就地编辑污染保存基线。
                loadedBindingModels: effBindings.slice(),
                loadedBoundTps: loadedTps,
                loadedSimpleBindings: loadedBindings.valid ? loadedBindings.value.slice() : [],
                // 层级/拓扑/对象投影是工程事实，必须从 canonical item 回填画布模型；
                // 它们已在 knownItemKeys 中，不能靠 unknown 兜底，否则保存重开即丢失。
                kitId: w.kitId || "",
                groupId: w.groupId || "",
                objectRef: w.objectRef || "",
                objectName: w.objectName || "",
                objectTypeId: w.objectTypeId || "",
                memberRefs: readList(w.memberRefs, "memberRefs").valid
                    ? readList(w.memberRefs, "memberRefs").value : [],
                connections: readList(w.connections, "connections").valid
                    ? readList(w.connections, "connections").value : [],
                unknown: unkn
            }
        })
    }
    // #1177 P0-B/#3：在工程真实页面之间切换（按真实 page.id 索引），并保留当前页未保存编辑。
    // Keep tabs strictly as a projection of the single authoritative page
    // collection. Never mutate only pageModel: it is not saved to .hy.
    function adoptEditingPages(index) {
        const document = projectDocumentController.editingDocument || {}
        const result = root.readList((document.project || {}).pages, "pages")
        if (!result.valid) {
            root.showStatus("画面列表更新失败：工程页面无效")
            return false
        }
        const pages = result.value
        root._syncingFromController = true
        try {
            root._loadedPages = pages
            root.pageModel = pages.map(function (pg) {
                return { pageName: pg.title || pg.id || "未命名页",
                         templateName: pg.id || "" }
            })
            root.currentPageIndex = Math.max(0, Math.min(index, pages.length - 1))
            const page = pages[root.currentPageIndex] || {}
            const list = root.readList(page.items, "items")
            root.canvasWidgets = list.valid ? root.mapItems(list.value) : []
            root.clearWidgetSelection()
            root._resetUndo()
            root.lastCanvasWidgets = root.canvasWidgets
            if (root.shellRoot) {
                root.shellRoot._loadedPages = pages.slice()
                root.shellRoot._loadedPagesProjectId = root.projectId
                root.shellRoot.lastCanvasWidgets = root.canvasWidgets
                root.shellRoot.projectDirty = true
            }
        } finally {
            root._syncingFromController = false
        }
        return true
    }
    function createCanvasPage() {
        const ctrl = projectDocumentController
        if (!root.hasProject || !ctrl || !ctrl.hasEditingSession
                || typeof ctrl.addEditingPage !== "function") {
            root.showStatus("无法新增画面：工程编辑会话不可用")
            return false
        }
        const pages = root._loadedPages || []
        const title = "新页面" + (pages.length + 1)
        const created = ctrl.addEditingPage(title, ctrl.editingRevision)
        if (!created || !created.id) {
            root.showStatus("新增画面失败：" + (ctrl.lastError || "工程拒绝修改"))
            return false
        }
        if (!root.adoptEditingPages(pages.length)) return false
        root.showStatus("已新增画面：" + title)
        return true
    }
    // 待删画面请求：由 Shell 传入并绑定工程身份 / 目标画面 id / 预期修订。
    // 确认与落盘前均重新校验，防止上下文切换后删除错误对象（#1177 负责人复核）。
    property var pendingDeleteRequest: ({})

    function _resolvePendingDeletePage() {
        const req = root.pendingDeleteRequest || {}
        const ctrl = projectDocumentController
        const pages = root._loadedPages || []
        const targetId = String(req.pageId || "")
        const requestProjectId = String(req.projectId || "")
        if (!targetId) return { ok: false, reason: "缺少目标画面身份" }
        // 完整身份校验（#1177 复核）：缺工程 id / 缺修订 / 类型错误一律拒绝，不能跳过。
        if (!requestProjectId) return { ok: false, reason: "删除请求缺少工程身份" }
        if (typeof req.revision !== "number" || !isFinite(req.revision)
                || req.revision < 0 || Math.floor(req.revision) !== req.revision) {
            return { ok: false, reason: "删除请求缺少有效预期修订" }
        }
        if (!root.hasProject || !ctrl || !ctrl.hasEditingSession
                || typeof ctrl.removeEditingPage !== "function") {
            return { ok: false, reason: "工程编辑会话不可用" }
        }
        if (pages.length <= 1) return { ok: false, reason: "必须保留至少一个工程画面" }
        // 工程身份不符 → 切换工程后的过期请求，必须拒绝
        if (requestProjectId !== String(root.projectId || "")) {
            return { ok: false, reason: "目标工程已变化，已取消删除" }
        }
        // 修订过期 → 期间发生了其它编辑，不能用旧身份删除
        if (req.revision !== ctrl.editingRevision) {
            return { ok: false, reason: "工程在确认期间已变更，已取消删除" }
        }
        let idx = -1
        let page = null
        for (let i = 0; i < pages.length; ++i) {
            if (String(pages[i].id || "") === targetId) { idx = i; page = pages[i]; break }
        }
        if (!page || idx < 0) return { ok: false, reason: "目标画面已不存在，已取消删除" }
        // 目标必须是当前页签，避免确认期间用户切到另一画面后误删
        if (idx !== root.currentPageIndex) {
            return { ok: false, reason: "当前画面已切换，已取消删除" }
        }
        return { ok: true, index: idx, page: page, expectedRevision: req.revision }
    }

    function deleteCanvasPage() {
        const resolved = root._resolvePendingDeletePage()
        if (!resolved.ok) {
            root.showStatus("删除画面失败：" + resolved.reason)
            root.pendingDeleteRequest = ({})
            return false
        }
        const ctrl = projectDocumentController
        const page = resolved.page
        // 使用请求捕获的预期修订，而不是当前修订：确保确认期间的并发编辑会使命令失败。
        if (!ctrl.removeEditingPage(page.id, resolved.expectedRevision)) {
            root.showStatus("删除画面失败：" + (ctrl.lastError || "工程拒绝修改"))
            root.pendingDeleteRequest = ({})
            return false
        }
        if (!root.adoptEditingPages(Math.min(resolved.index, (root._loadedPages || []).length - 2))) {
            root.pendingDeleteRequest = ({})
            return false
        }
        root.showStatus("已删除画面：" + (page.title || page.id))
        root.pendingDeleteRequest = ({})
        return true
    }

    // request：{ projectId, pageId, label, revision }，来自 Shell 的资源树删除入口。
    function requestDeleteCanvasPage(request) {
        root.pendingDeleteRequest = (request && typeof request === "object") ? request : ({})
        const resolved = root._resolvePendingDeletePage()
        if (!resolved.ok) {
            root.showStatus("删除画面失败：" + resolved.reason)
            root.pendingDeleteRequest = ({})
            return false
        }
        const page = resolved.page
        const items = page.items
        const count = items && typeof items.length === "number" ? items.length : 0
        deletePageConfirmLabel.text =
            "确定删除画面「" + (page.title || root.pendingDeleteRequest.label || page.id) +
            "」及其 " + count + " 个对象？\n" +
            "删除后立即更新当前工程；保存前不会写入磁盘，且不能通过画布撤销恢复该页面。"
        deletePageConfirm.open()
        return true
    }

    function applyPageIndex(index) {
        // 以「存在且 length>0」判定（Qt 嵌套 QVariantList 暴露为 QJSValue 类数组，Array.isArray 为 false）。
        if (!root._loadedPages || root._loadedPages.length === 0) return
        const i = (index >= 0 && index < root._loadedPages.length) ? index : 0
        // Clicking the active tab is not a context switch. In particular,
        // it must not silently destroy the user's Undo/Redo history.
        if (i === root.currentPageIndex) return
        // A real page switch invalidates page-local Undo/Redo history.
        root._resetUndo()
        // 先把当前页编辑写回缓存，避免切换丢失（#1177 U2 跨页共享编辑身份）。
        if (root.currentPageIndex >= 0 && root.currentPageIndex < root._loadedPages.length
                && Array.isArray(canvasWidgets)) {
            const cur = root._loadedPages[root.currentPageIndex] || {}
            root._loadedPages[root.currentPageIndex] = Object.assign({}, cur, { items: buildItemsFromCanvas() })
            // #1177 ENG-P0/Fix-D：切页写回时也同步到壳缓存。
            if (root.shellRoot) {
                const sp = (root.shellRoot._loadedPages || []).slice()
                sp[root.currentPageIndex] = root._loadedPages[root.currentPageIndex]
                root.shellRoot._loadedPages = sp
                root.shellRoot._loadedPagesProjectId = projectId
            }
        }
        root.currentPageIndex = i
        const page = root._loadedPages[i] || {}
        const items = page.items
        // 以 length 判定（同 loadCanvasLayout：QJSValue 类数组 Array.isArray 为 false）。
        const hasItems = !!(items && items.length > 0)
        // 页切换只是投影既有工程事实，不是用户编辑；必须与 loadCanvasLayout 一样
        // 抑制 onCanvasWidgetsChanged 回写，否则仅切页就会推进 Controller 修订。
        root._syncingFromController = true
        try {
            canvasWidgets = hasItems ? mapItems(items) : []
        } finally {
            root._syncingFromController = false
        }
        if (!hasItems) {
            root.clearWidgetSelection()
            // Other workspaces must see this EMPTY page, not the previous
            // page's cached objects after the user changes tabs.
            root.lastCanvasWidgets = []
            if (root.shellRoot) root.shellRoot.lastCanvasWidgets = []
            root.showStatus("画布为空：" + (page.title || page.id || "页面"))
            root.switchPage(i)
            return
        }
        root.clearWidgetSelection()
        root.lastCanvasWidgets = canvasWidgets
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = canvasWidgets
        root.showStatus("已切换至：" + (page.title || page.id || "页面"))
        root.switchPage(i)
    }
    function loadCanvasLayout() {
        if (!projectDocumentController) {
            root.showStatus("载入失败：无工程会话")
            return false
        }
        const src = (root.projectSourcePath && root.projectSourcePath.length > 0)
            ? root.projectSourcePath
            : root.canvasProjectPath
        if (!src) {
            root.showStatus("载入失败：无工程路径")
            return false
        }
        // Re-entering canvas must project the current editing authority, not
        // reload an older disk snapshot. tags/bindings or an earlier canvas visit may
        // have unsaved changes. An explicit open (including the same project ID)
        // always reads its requested file instead.
        const editing = projectDocumentController.hasEditingSession
            ? projectDocumentController.editingDocument : null
        const editingProject = editing && editing.project ? editing.project : null
        const explicitOpen = root.shellRoot && root.shellRoot._pendingProject
        const reuseEditing = !explicitOpen && editingProject
            && String(editingProject.projectId || "") === String(root.projectId)
        const doc = reuseEditing ? editing : projectDocumentController.loadProject(src)
        if (!doc || !doc.project) {
            // #1177 P0-B Task2：文件缺失/损坏时清空画布与页面（如新建工程尚无 .hy），避免残留上一工程内容。
            root.setCanvasWidgetsSilently([])
            root.clearWidgetSelection()
            root._loadedPages = []
            root.pageModel = []
            const le = projectDocumentController.lastError
            const detail = (typeof le === "function") ? le.call(projectDocumentController) : le
            root.showStatus("载入失败：" + (detail ? detail : "无内容"))
            return false
        }
        const pagesRes = readList((doc.project && doc.project.pages) ? doc.project.pages : doc.pages, "pages")
        if (!pagesRes.valid) {
            root.showStatus("载入失败：工程 pages 字段类型错误（非数组）")
            return false
        }
        const pages = pagesRes.value
        // #1177 组态编辑：把载入的真实工程文档交给 C++ 作为本会话唯一权威。
        // 载入期抑制投影重建，仍由下方既有 load 逻辑设置页面/选中态。
        if (!reuseEditing && typeof projectDocumentController.beginEditing === "function") {
            root._syncingFromController = true
            try { projectDocumentController.beginEditing(doc) } finally { root._syncingFromController = false }
        }
        // #1177 闭环/#3：画面页签真正来自工程 presentation.pages（真实页面 id，如 page-pump-station），
        // 绝不用编辑器页编号 canvas 充当工程画面 id。
        root.pageModel = pages.map(function (pg) {
            return { pageName: (pg && (pg.title || pg.id)) ? (pg.title || pg.id) : "未命名页",
                     templateName: (pg && pg.id) ? pg.id : "" }
        })
        root._loadedPages = pages
        // 载入（打开工程/重新载入）重置撤销历史：撤销不应跨越工程载入边界。
        root._resetUndo()
        // #1177 ENG-P0/Fix-D：把真实工程页面缓存发布到壳，使跨页保存（画布被销毁时）仍能落盘。
        if (root.shellRoot) {
            root.shellRoot._loadedPages = pages.slice()
            root.shellRoot._loadedPagesProjectId = projectId
        }
        // #1177 #3：默认进入工程 entryPageId 对应画面；缺失时取第一页。
        const entryId = (doc.project && doc.project.entryPageId) ? doc.project.entryPageId : ""
        let entryIdx = 0
        if (entryId) {
            for (let i = 0; i < pages.length; i++) {
                if (pages[i] && pages[i].id === entryId) { entryIdx = i; break }
            }
        }
        if (pages.length === 0) {
            // #1177 #4：工程没有画面（presentation 无 pages）——真实状态，非失败。
            root.currentPageIndex = 0
            root.setCanvasWidgetsSilently([])
            root.clearWidgetSelection()
            root.showStatus("工程没有画面（presentation 无 pages）")
            return true
        }
        root.currentPageIndex = entryIdx
        const target = pages[entryIdx] || {}
        // #1177：Qt 把嵌套 QVariantList 暴露为 QJSValue 类数组（有长度、可索引、可 map，
        // 但 Array.isArray 为 false）。统一经 readList 归一化为原生数组后再判定，避免把真实
        // 工程画面误判为空画布，也能对错误字段类型给出明确错误（不静默转空画布）。
        const itemsRes = readList(target.items, "items")
        if (!itemsRes.valid) {
            root.showStatus("载入失败：页面 " + (target.title || target.id || "?") + " 的 items 字段类型错误（非数组）")
            root.setCanvasWidgetsSilently([])
            root.clearWidgetSelection()
            return false   // #1177 P0-B #3：类型错误必须失败关闭，不得标记成功
        }
        if (itemsRes.value.length === 0) {
            // #1177 #4：画面存在但为空——真实空画布，非加载失败。
            root.setCanvasWidgetsSilently([])
            root.clearWidgetSelection()
            root.lastCanvasWidgets = []
            if (root.shellRoot) root.shellRoot.lastCanvasWidgets = []
            root.showStatus("画布为空：" + (target.title || target.id || "页面"))
            return true
        }
        // 载入期同样必须抑制投影回写：否则本次重投影会经 onCanvasWidgetsChanged
        // 调 syncEditingPageItems，用刚重建的页面内容反向推进 revision，随后
        // editingDocumentChanged 再重投影，可能把尚未注入的图元覆盖为空页。
        root._syncingFromController = true
        try {
            canvasWidgets = mapItems(itemsRes.value)
        } finally {
            root._syncingFromController = false
        }
        root.clearWidgetSelection()
        // #1177 模型实例与影响（modelInstances）：发布实例快照（含继承的类型默认绑定）供跨页阅读。
        root.lastCanvasWidgets = canvasWidgets
        if (root.shellRoot) root.shellRoot.lastCanvasWidgets = canvasWidgets
        // #1177 版本化模板：若 modelInstances 触发了「升级某实例到类型当前定义」，在载入后应用。
        if (root.shellRoot && root.shellRoot.pendingUpgradeWidgetId) {
            const pid = root.shellRoot.pendingUpgradeWidgetId
            root.shellRoot.pendingUpgradeWidgetId = ""
            root.upgradeWidgetToCurrentType(pid)
        }
        // #1177 GUI 打磨：若 modelInstances 触发了「删除某类型的全部实例」，在载入后应用（内存删除，待保存落盘）。
        if (root.shellRoot && root.shellRoot.pendingDeleteType) {
            const dt = root.shellRoot.pendingDeleteType
            root.shellRoot.pendingDeleteType = ""
            root.removeCanvasWidgetsByType(dt)
        }
        root.showStatus("已打开 " + (root.projectName || root.projectId))
        // 首次载入完成后即尝试适应画布；不再只依赖 viewport 尺寸变化（尺寸可能已稳定）。
        root.autoFitOnce()
        return true
    }

    Layout.fillWidth: true
    Layout.fillHeight: true
    color: canvasTone

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Rectangle {
            // 单画面已经由全局编辑会话/资源树标识，不重复占用一整行。
            visible: !root.embeddedWorkbenchRenderer && (!root.shellRoot || root.pageModel.length !== 1)
            Layout.fillWidth: true
            radius: HyTokens.radiusSm
            color: root.panel
            border.width: HyTokens.borderWidthDefault
            border.color: root.border
            implicitHeight: 38

            Flickable {
                id: canvasPageTabs
                anchors.fill: parent
                anchors.margins: HyTokens.spaceXs
                contentWidth: pageTabRow.implicitWidth
                contentHeight: height
                clip: true
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.horizontal: ScrollBar {}
                function ensureVisible(tab) {
                    if (!tab) return
                    const left = tab.x
                    const right = left + tab.width
                    if (left < contentX) contentX = left
                    else if (right > contentX + width)
                        contentX = Math.min(right - width, Math.max(0, contentWidth - width))
                }
                Connections {
                    target: root
                    function onCurrentPageIndexChanged() {
                        Qt.callLater(function() { canvasPageTabs.ensureVisible(canvasPageRepeater.itemAt(root.currentPageIndex)) })
                    }
                }
                RowLayout {
                id: pageTabRow
                height: canvasPageTabs.height
                spacing: HyTokens.spaceXs

                Repeater {
                    id: canvasPageRepeater
                    model: pageModel

                    delegate: Rectangle {
                        id: canvasPageTab
                        objectName: "canvasPageTab-" + index
                        required property int index
                        required property string pageName
                        required property string templateName
                        implicitWidth: Math.max(100, pageTabLabel.implicitWidth + 30)
                        implicitHeight: 30
                        radius: HyTokens.radiusSm
                        color: index === currentPageIndex ? root.panelAlt : "transparent"
                        border.width: activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                        border.color: activeFocus || index === currentPageIndex ? root.accent : "transparent"
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: pageName
                        Accessible.checkable: true
                        Accessible.checked: index === root.currentPageIndex
                        onActiveFocusChanged: if (activeFocus) canvasPageTabs.ensureVisible(canvasPageTab)
                        Keys.onReturnPressed: root.applyPageIndex(index)
                        Keys.onSpacePressed: root.applyPageIndex(index)

                        Text {
                            id: pageTabLabel
                            anchors.centerIn: parent
                            text: pageName
                            color: index === currentPageIndex ? ink : mutedInk
                            font.pixelSize: 12
                            font.bold: index === currentPageIndex
                            font.family: bodyFont
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.applyPageIndex(index)
                            }
                        }
                    }
                }

                Rectangle {
                    implicitWidth: 158
                    implicitHeight: 30
                    radius: 8
                    color: pageModel && pageModel.length === 0 ? panelAlt : "transparent"
                    border.width: 1
                    border.color: pageModel && pageModel.length === 0 ? accent : border
                    visible: !pageModel || pageModel.length === 0

                    Text {
                        anchors.centerIn: parent
                        // No canonical page exists yet: do not invent a
                        // selected "overview" page in the editor tab strip.
                        text: "暂无画面"
                        color: mutedInk
                        font.pixelSize: 12
                        font.bold: true
                        font.family: bodyFont
                    }
                }

                // Only real canonical screen tabs belong here. Data and model
                // editors are reached through their actual workspace navigation;
                // do not display decorative, non-functional editor tabs.

                }
            }
        }

        DesignerComponents.HyCanvasToolbar {
            objectName: "canvasToolbar"
            visible: !root.embeddedWorkbenchRenderer
            Layout.fillWidth: true
            currentPageTitle: root.currentPageTitle
            currentPageTemplateLabel: root.currentPageTemplateLabel
            selectedItemNodeLabel: "" // selected-object identity belongs to the reading strip below
            currentTool: root.currentTool
            selectedLibraryActive: true
            dockAvailable: root.toolboxCanDock
            dockOpen: root.toolboxVisible
            onToggleDockRequested: root.toolboxOpen = !root.toolboxOpen
            bottomPanelVisible: root.bottomPanelVisible
            canvasZoom: root.canvasZoom
            panelColor: root.panel
            panelAltColor: root.panelAlt
            borderColor: root.border
            inkColor: root.ink
            mutedInkColor: root.mutedInk
            accentColor: root.accent
            headingFontFamily: root.headingFont
            bodyFontFamily: root.bodyFont
            monoFontFamily: root.monoFont
            onInsertRequested: {
                // Insert 是明确的「打开构件库选择器」命令；宽窗口下旧行为只切换侧栏开关，
                // 用户看不到任何反馈。统一打开同一个 libraryOverlay，不建第二资产库。
                libraryOverlay.visible = true
            }
            onToggleToolRequested: root.currentTool = (root.currentTool === "select" ? "pan" : "select")
            onFitCanvasRequested: root.fitCanvas()
            onResetCanvasRequested: root.resetCanvas()
            onToggleBottomPanelRequested: root.bottomPanelVisible = !root.bottomPanelVisible
            onZoomOutRequested: root.manualZoom(-10)
            onZoomInRequested: root.manualZoom(10)
            selectionCount: root.selectionCount
            selectableCount: (canvasWidgets || []).length
            multiSelect: root.multiSelect
            canUndo: root.canUndo
            canRedo: root.canRedo
            canDeleteSelection: root.selectionCount > 0
            onAlignRequested: function (mode) { root.alignSelected(mode) }
            onDistributeRequested: function (axis) { root.distributeSelected(axis) }
            onBringToFrontRequested: root.bringToFront()
            onSendToBackRequested: root.sendToBack()
            onDuplicateRequested: root.duplicateSelectedWidget()
            onDeleteRequested: root.removeSelectedWidgets()
            onUndoRequested: root.undo()
            onRedoRequested: root.redo()
            onToggleMultiSelectRequested: {
                if (root.multiSelect) {
                    const ids = root.selectedWidgetIds.slice()
                    root.setWidgetSelection(ids.length === 1 ? ids : [], false)
                } else {
                    const ids = root._selectedIndexes().map(function (i) { return root.canvasWidgets[i].id })
                    root.setWidgetSelection(ids, true)
                }
            }
            onSelectAllRequested: root.selectAllWidgets()
            onClearSelectionRequested: root.clearWidgetSelection()
            onDeleteSelectedRequested: root.removeSelectedWidgets()
            onGroupRequested: root.groupSelection()
            onUngroupRequested: root.ungroupSelection()
            onConnectRequested: {
                const sel = root.selectedWidgetIds.length === 1 ? root.selectedWidgetIds[0]
                    : (root.selectedWidgetIndex >= 0 && root.canvasWidgets[root.selectedWidgetIndex]
                       ? String(root.canvasWidgets[root.selectedWidgetIndex].id || "") : "")
                root.beginConnection(sel)
            }
        }



        // Fixed, unscaled editing context outside the engineering page.
        // It replaces the old 40-document-pixel white label and version
        // controls that covered real industrial graphics (especially thin
        // status lights). Selection does not reflow or zoom the viewport.
        Rectangle {
            id: readingStrip
            objectName: "canvasReadingStrip"
            Layout.fillWidth: true
            Layout.preferredHeight: readingLayout.implicitHeight + 2 * HyTokens.spaceXs
            visible: root.hasProject && !root.embeddedWorkbenchRenderer
            radius: HyTokens.radiusXs
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderStrong
            border.width: HyTokens.borderWidthDefault
            readonly property bool compact: width < 560
            readonly property bool asset: !!root.readingCard && root.readingCard.effectiveAsset
            readonly property bool failed: asset && root.readingCard.assetPreviewFailed
            readonly property string titleText: root.readingWidget ? root.readingWidgetTitle(root.readingWidget)
                : root.multiSelect && root.selectionCount > 0
                    ? "已选择 " + root.selectionCount + " 个图元" : "请选择图元"
            readonly property string detailText: {
                if (!root.readingWidget) return "选择后查看绑定、几何和版本"
                const c = root.readingCard
                const positions = c ? " · X " + Math.round(c.x) + " Y " + Math.round(c.y)
                    + " W " + Math.round(c.width) + " H " + Math.round(c.height) : ""
                const version = root.readingWidget.inherit === false ? " · 已冻结"
                    : root.isWidgetDrifted(root.readingWidget) ? " · 待升级" : ""
                return (failed ? "预览未加载 · " : "设计态 · 非现场 · ")
                    + root.readingBindingText(root.readingWidget) + version + positions
            }

            GridLayout {
                id: readingLayout
                anchors.fill: parent
                anchors.margins: HyTokens.spaceXs
                anchors.leftMargin: HyTokens.spaceSm
                anchors.rightMargin: HyTokens.spaceSm
                columns: readingStrip.compact ? 1 : 2
                columnSpacing: HyTokens.spaceSm
                rowSpacing: HyTokens.spaceXs

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    spacing: 0
                    Text {
                        objectName: "canvasReadingTitle"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: readingStrip.titleText
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        id: readingDetail
                        objectName: "canvasReadingDetail"
                        activeFocusOnTab: !!root.readingWidget
                        Accessible.role: Accessible.StaticText
                        Accessible.focusable: activeFocusOnTab
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: readingStrip.detailText
                        color: readingStrip.failed ? HyTokens.stateWarning : HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeControl
                        font.underline: activeFocus
                        elide: Text.ElideRight
                        Accessible.name: text
                    }
                    HoverHandler { id: readingHover }
                    ToolTip.visible: readingHover.hovered || readingDetail.activeFocus
                    ToolTip.delay: readingDetail.activeFocus ? 0 : 550
                    ToolTip.text: readingStrip.titleText + "\n" + readingStrip.detailText
                }

                RowLayout {
                    Layout.fillWidth: readingStrip.compact
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    spacing: HyTokens.spaceXs
                    HyToolButton {
                        objectName: "canvasReadingBinding"
                        text: "查看绑定"
                        tooltipText: "查看当前明确选中图元的绑定"
                        enabled: !!root.readingWidget
                        outlined: true
                        onClicked: if (root.readingWidget) root.bindingBadgeClicked(String(root.readingWidget.id))
                    }
                    HyToolButton {
                        objectName: "canvasReadingPin"
                        text: root.readingWidget && root.readingWidget.inherit === false ? "解冻" : "冻结"
                        tooltipText: "钉定／解除当前图元的类型版本"
                        enabled: readingStrip.asset
                        outlined: true
                        onClicked: if (root.readingWidget)
                            root.setWidgetPinned(root.readingWidget.id, root.readingWidget.inherit !== false)
                    }
                    HyToolButton {
                        objectName: "canvasReadingUpgrade"
                        text: "升级"
                        tooltipText: "执行现有类型升级检查与操作"
                        visible: !!root.readingWidget && root.isWidgetDrifted(root.readingWidget)
                        outlined: true
                        onClicked: if (root.readingWidget) root.upgradeWidgetToCurrentType(root.readingWidget.id)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6

            Rectangle {
                id: assetToolbox
                objectName: "canvasAssetToolbox"
                visible: root.toolboxVisible
                Layout.preferredWidth: 208
                Layout.fillHeight: true
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: 1
                clip: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "资产工具箱"; font.bold: true; Layout.fillWidth: true }
                        ToolButton { text: "‹"; onClicked: root.toolboxOpen = false }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.armedAsset ? "点击画布放置 · Esc 取消" : "单击选择后放置，或拖入画布"
                        color: HyTokens.textSecondary
                        wrapMode: Text.WordWrap
                    }
                    DesignerComponents.HyComponentLibraryPanel {
                        objectName: "canvasDockedLibrary"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        compact: true
                        assetComponents: root.toolboxComponents
                        assetKits: root.toolboxKits
                        onPlacementRequested: function(info) { root.armAsset(info) }
                        onDoubleClicked: function(widgetType, displayName, widgetInfo) { root.insertAtCenter(widgetInfo) }
                        onKitDoubleClicked: function(kitInfo) { root.insertAtCenter(kitInfo) }
                    }
                }
            }
            Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            id: canvasViewport
            radius: HyTokens.radiusXs
            color: root.canvasTone
            border.width: HyTokens.borderWidthDefault
            border.color: root.canvasFrame
            clip: true
            onWidthChanged: root.viewportChanged()
            onHeightChanged: root.viewportChanged()


            // 画布标尺（rulers）：顶部水平 + 左侧垂直，随缩放/平移更新刻度
            Item {
                id: rulersLayer
                anchors.fill: parent
                z: 60
                clip: false

                function genTicks(viewportSpan, origin, pan, zoom, pageSpan) {
                    var scale = zoom / 100.0
                    var pageStart = origin + (viewportSpan - pageSpan * scale) / 2 + pan
                    var step = 100
                    var screenStep = step * scale
                    while (screenStep < 50 && step < 12800) { step *= 2; screenStep = step * scale }
                    while (screenStep > 160 && step > 12) { step = step / 2; screenStep = step * scale }
                    var ticks = []
                    var firstCx = Math.floor((0 - pageStart) / screenStep) * step
                    for (var cx = firstCx; cx <= pageSpan + 1000; cx += step) {
                        var s = pageStart + cx * scale
                        if (s > viewportSpan + origin + screenStep) break
                        if (s < origin - screenStep) continue
                        ticks.push({ pos: s, label: String(cx), major: (Math.round(Math.abs(cx)) % (step * 5)) < 1 })
                    }
                    return ticks
                }

                property var hTicks: genTicks(canvasViewport.width - canvasRulerSize, canvasRulerSize, canvasPanX, canvasZoom, currentPageWidth)
                property var vTicks: genTicks(canvasViewport.height - canvasRulerSize, canvasRulerSize, canvasPanY, canvasZoom, currentPageHeight)

                Rectangle {
                    x: 0; y: 0; width: canvasRulerSize; height: canvasRulerSize
                    color: HyTokens.surfacePanelAlt
                    border.width: 1; border.color: HyTokens.borderSubtle
                }
                Rectangle {
                    x: canvasRulerSize; y: 0
                    width: canvasViewport.width - canvasRulerSize; height: canvasRulerSize
                    color: HyTokens.surfacePanelAlt
                    border.width: 1; border.color: HyTokens.borderSubtle
                    clip: true
                    Repeater {
                        model: rulersLayer.hTicks
                        delegate: Item {
                            required property var modelData
                            x: modelData.pos; y: 0; width: 1; height: canvasRulerSize
                            Rectangle {
                                x: 0; y: canvasRulerSize - 5; width: 1; height: 5
                                color: modelData.major ? HyTokens.borderStrong : HyTokens.borderSubtle
                            }
                            Text {
                                visible: modelData.major
                                x: 2; y: 2
                                text: modelData.label
                                font.pixelSize: 9
                                color: HyTokens.textSecondary
                                font.family: root.bodyFont
                            }
                        }
                    }
                }
                Rectangle {
                    x: 0; y: canvasRulerSize
                    width: canvasRulerSize; height: canvasViewport.height - canvasRulerSize
                    color: HyTokens.surfacePanelAlt
                    border.width: 1; border.color: HyTokens.borderSubtle
                    clip: true
                    Repeater {
                        model: rulersLayer.vTicks
                        delegate: Item {
                            required property var modelData
                            x: 0; y: modelData.pos; height: 1; width: canvasRulerSize
                            Rectangle {
                                y: 0; x: canvasRulerSize - 5; height: 1; width: 5
                                color: modelData.major ? HyTokens.borderStrong : HyTokens.borderSubtle
                            }
                            Text {
                                visible: modelData.major
                                x: 2; y: 1
                                text: modelData.label
                                font.pixelSize: 9
                                color: HyTokens.textSecondary
                                font.family: root.bodyFont
                                rotation: -90
                                transformOrigin: Text.TopLeft
                            }
                        }
                    }
                }
            }

            Item {
                id: emptyStateOverlay
                anchors.fill: parent
                visible: !root.hasProject

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 16

                    Rectangle {
                        implicitWidth: 64
                        implicitHeight: 64
                        radius: 16
                        color: accent
                        opacity: 0.15
                        Text { anchors.centerIn: parent; text: "▣"; color: accent; font.pixelSize: 28; font.bold: true }
                    }

                    Text {
                        text: "No Project"
                        color: ink
                        font.pixelSize: 18
                        font.bold: true
                        font.family: headingFont
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: "Open or create a project to start designing."
                        color: mutedInk
                        font.pixelSize: 12
                        font.family: bodyFont
                        Layout.alignment: Qt.AlignHCenter
                    }
                }
            }

            // #1177 GUI 打磨：画布无实例时的空态引导（与 No Project 空态互补）。
            Item {
                anchors.fill: parent
                visible: root.hasProject && (!root.canvasWidgets || root.canvasWidgets.length === 0)

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 12

                    Rectangle {
                        implicitWidth: 56; implicitHeight: 56; radius: 14
                        color: accent; opacity: 0.12
                        Text { anchors.centerIn: parent; text: "＋"; color: accent; font.pixelSize: 26; font.bold: true }
                    }
                    Text {
                        text: "画布暂无实例"
                        color: ink
                        font.pixelSize: 16; font.bold: true; font.family: root.headingFont
                        Layout.alignment: Qt.AlignHCenter
                    }
                    Text {
                        text: "从模型库拖入可复用类型，或在组件库实例化后将落位于此；实例的继承 / 冻结 / 升级在此管理。"
                        color: root.mutedInk
                        font.pixelSize: 12; font.family: root.bodyFont
                        Layout.alignment: Qt.AlignHCenter
                        Layout.maximumWidth: 460
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }

            Item {
                id: canvasDropZone
                objectName: "canvasDropZone"
                // A child z cannot lift it above a later sibling of its parent.
                // Stack the whole page above the viewport background hit area.
                z: 1
                width: currentPageWidth
                height: currentPageHeight
                scale: canvasZoom / 100.0
                transformOrigin: Item.TopLeft
                x: Math.round(canvasRulerSize + (canvasViewport.width - canvasRulerSize - width * scale) / 2 + canvasPanX)
                y: Math.round(canvasRulerSize + (canvasViewport.height - canvasRulerSize - height * scale) / 2 + canvasPanY)
                visible: root.hasProject

                Rectangle {
                    anchors.fill: parent
                    color: currentPageBackgroundColor
                    border.width: 1
                    border.color: canvasFrame
                }

                // 自适应网格：随缩放保持专业密度；每 5 格为主网格线（更强调）。
                Repeater {
                    model: Math.max(0, Math.floor(canvasDropZone.width / root.effectiveGridStep()) + 1)
                    Rectangle {
                        required property int index
                        x: index * root.effectiveGridStep()
                        y: 0
                        width: 1
                        height: canvasDropZone.height
                        color: (index % 5 === 0) ? HyTokens.borderStrong : HyTokens.borderSubtle
                        opacity: (index % 5 === 0) ? 0.5 : 0.25
                    }
                }
                Repeater {
                    model: Math.max(0, Math.floor(canvasDropZone.height / root.effectiveGridStep()) + 1)
                    Rectangle {
                        required property int index
                        x: 0
                        y: index * root.effectiveGridStep()
                        width: canvasDropZone.width
                        height: 1
                        color: (index % 5 === 0) ? HyTokens.borderStrong : HyTokens.borderSubtle
                        opacity: (index % 5 === 0) ? 0.5 : 0.25
                    }
                }

                // #1177 P0-B：固定「煤矿皮带运输系统」演示场景不得作为正式工程画布默认内容
                // （禁止伪装为用户工程）。该场景保留为明确标记的参考资产（DesignerOverviewReplica 组件），
                // 仅可在独立的「参考资产」视图中显式呈现，不在此作为 canvas 内容渲染。

                // 工艺连接线：绘制在工程事实 allConnections 上，位于图元层之下。
                Canvas {
                    id: connectionCanvas
                    anchors.fill: parent
                    z: 2
                    antialiasing: true
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        const cs = root.allConnections
                        for (let i = 0; i < cs.length; ++i) {
                            const c = cs[i]
                            const a = root.widgetForConnectionPreview(root.widgetById(c.fromId))
                            const b = root.widgetForConnectionPreview(root.widgetById(c.toId))
                            if (!a || !b) continue
                            const p1 = Geometry.portPoint(a, c.fromPort || "out")
                            const p2 = Geometry.portPoint(b, c.toPort || "in")
                            const color = c.medium === "air" ? root.tokens.chartSeries2
                                : c.medium === "oil" ? root.tokens.pageWarningAmber : root.tokens.chartSeries1
                            const bend = Math.max(24, Math.abs(p2.x - p1.x) * 0.45)
                            ctx.beginPath()
                            ctx.moveTo(p1.x, p1.y)
                            ctx.bezierCurveTo(p1.x + bend, p1.y, p2.x - bend, p2.y, p2.x, p2.y)
                            ctx.lineWidth = 3
                            ctx.strokeStyle = color
                            ctx.stroke()
                            ctx.beginPath()
                            ctx.arc(p1.x, p1.y, 5, 0, Math.PI * 2)
                            ctx.arc(p2.x, p2.y, 5, 0, Math.PI * 2)
                            ctx.fillStyle = color
                            ctx.fill()
                        }
                        // 未连接的端口也可见：让“可组态”在画面上被看出来。
                        for (let i = 0; i < root.canvasWidgets.length; ++i) {
                            const w = root.widgetForConnectionPreview(root.canvasWidgets[i])
                            if (!w) continue
                            const ports = [
                                { name: "in", p: Geometry.portPoint(w, "in") },
                                { name: "out", p: Geometry.portPoint(w, "out") }
                            ]
                            for (let k = 0; k < ports.length; ++k) {
                                const pp = ports[k].p
                                ctx.beginPath()
                                ctx.arc(pp.x, pp.y, 4, 0, Math.PI * 2)
                                ctx.fillStyle = HyTokens.surfacePanel
                                ctx.fill()
                                ctx.lineWidth = 1.5
                                ctx.strokeStyle = HyTokens.textSecondary
                                ctx.stroke()
                            }
                        }
                    }
                    Connections {
                        target: root
                        function onCanvasWidgetsChanged() { connectionCanvas.requestPaint() }
                        function onGroupDragPreviewChanged() { connectionCanvas.requestPaint() }
                    }
                }

                Item {
                    id: canvasItemsLayer
                    anchors.fill: parent
                    z: 3

                    // Unoccupied pixels fall through to viewport pan/deselect/marquee.
                    Repeater {
                        id: widgetRepeater
                        model: root.canvasWidgets
                        delegate: Rectangle {
                            id: widgetCard
                            objectName: "canvasWidget_" + String(modelData.id || "")
                            // 审计 P0-5：画布图元有可合成的可访问名称与选中态，读屏可定位。
                            activeFocusOnTab: true
                            Accessible.role: Accessible.ListItem
                            Accessible.name: String(modelData.displayLabel || modelData.typeLabel || modelData.id || "图元")
                            Accessible.description: "画布图元；绑定目标见信息条"
                            Accessible.checkable: true
                            Accessible.checked: (root.selectedWidgetIds || []).indexOf(String(modelData.id || "")) >= 0
                                                || (root.selectedWidgetIndex === index && root.selectedWidgetIds.length === 0)
                            Accessible.focusable: true
                            // 捕获外层委托索引：嵌套 Repeater（手柄）会遮蔽 index。
                            readonly property int cardIndex: index
                            required property var modelData
                            required property int index
                            // 资产入口统一走同一解析结果：缓存直推也不得绕过锁定版本校验。
                            // resolveAssetEntry 对非锁定资产/工程内用户类型仍会返回原缓存 URI。
                            readonly property var assetEntry: (typeof root.resolveAssetEntry === "function")
                                ? root.resolveAssetEntry(modelData)
                                : { designer: modelData.designerEntryUri || "",
                                    runtime: modelData.runtimeEntryUri || "" }
                            readonly property string resolvedDesigner: modelData.fromAssetCatalog
                                ? String(assetEntry.designer || "") : String(modelData.designerEntryUri || "")
                            readonly property string resolvedRuntime: modelData.fromAssetCatalog
                                ? String(assetEntry.runtime || "") : String(modelData.runtimeEntryUri || "")
                            readonly property bool effectiveAsset: modelData.fromAssetCatalog || resolvedDesigner.length > 0
                            readonly property string typeLabel: root.widgetTypeLabel(modelData)
                            readonly property bool assetPreviewFailed: effectiveAsset && designerHost.previewFailed
                            // Keyboard reaches the same selected-object reading
                            // context as pointer selection, without editing the page.
                            Keys.onReturnPressed: if (root.currentTool === "select" && !root.armedAsset)
                                root.setWidgetSelection([modelData.id], false)
                            Keys.onSpacePressed: if (root.currentTool === "select" && !root.armedAsset)
                                root.setWidgetSelection([modelData.id], false)
                            HoverHandler { id: objectReadingHover }
                            ToolTip.visible: objectReadingHover.hovered && root.currentTool === "select" && !root.armedAsset
                            ToolTip.delay: 650
                            // Canonical source lookup is needed only for the
                            // hovered object's help, not every offscreen item.
                            ToolTip.text: objectReadingHover.hovered ? root.readingWidgetTitle(modelData) + "\n" + root.readingBindingText(modelData) : ""
                            x: modelData.x
                            y: modelData.y
                            transform: Translate {
                                x: root.groupDragOffset(modelData.id).x
                                y: root.groupDragOffset(modelData.id).y
                            }
                            width: modelData.w
                            height: modelData.h
                            // #1177 GUI 打磨：拖拽时实时对齐吸附 + 显示对齐线（仅被拖拽实例计算）。
                            onXChanged: {
                                if (root.draggingWidgetIndex !== index) return
                                const s = root.computeAlignSnap(index, x, y, width, height)
                                root.alignGuides = s.guides
                                if (s.x !== x) x = s.x
                            }
                            onYChanged: {
                                if (root.draggingWidgetIndex !== index) return
                                const s = root.computeAlignSnap(index, x, y, width, height)
                                root.alignGuides = s.guides
                                if (s.y !== y) y = s.y
                            }
                            radius: 8
                            color: effectiveAsset ? "transparent" : modelData.color
                            border.width: effectiveAsset ? 0 : 2
                            border.color: root.selectedWidgetIndex >= 0 && root.canvasWidgets[root.selectedWidgetIndex] && root.canvasWidgets[root.selectedWidgetIndex].id === modelData.id ? tokens.pageAccentPrimary : tokens.pageSurfacePanelRaised

                            // #1177 阶段 B：资产组件按 catalog 指定的 designerEntryUri 真实渲染（设计态预览）。
                            DesignerComponents.HyComponentHost {
                                id: designerHost
                                anchors.fill: parent
                                objectName: "industrialComponentHost"   // 供无头回归断言 Loader 真正 Ready（非 fallback）
                                // Offline read-only is not a real data connection.
                                offlinePreview: !root.simulationPreviewEnabled
                                // #1177 C6：资产实例一律让 host 可见。此前用 host 自身
                                // `designerEntry` 判断会把解析失败的图元整块隐藏成纯白卡；
                                // 现在由 host 的「预览未加载」错误态明确告知，不再留白冒充组件。
                                visible: effectiveAsset
                                componentMetadata: ({
                                    designerEntryUri: resolvedDesigner,
                                    runtimeEntryUri: resolvedRuntime,
                                    // #1177 阶段 D：合并资产默认 bindingModels 与用户在 bindings 写入的
                                    // objectBindings（按 targetProperty 去重，用户绑定覆盖默认），
                                    // 使画布 live 组件按用户绑定显示真实标签值。
                                    bindingModels: root.previewBindingModels(modelData),
                                    id: modelData.assetId,
                                    assetId: modelData.assetId,
                                    sourceVersion: modelData.sourceVersion,
                                    name: modelData.label,
                                    type: modelData.componentType
                                })
                                // 直接传工程里的 componentProperties（含 title/label），
                                // 不再用空值覆盖，否则预览组件标题会被抹成空白。
                                componentProperties: modelData.componentProperties || {}
                                selected: root.selectedWidgetIndex >= 0 && root.canvasWidgets[root.selectedWidgetIndex] && root.canvasWidgets[root.selectedWidgetIndex].id === modelData.id
                                onBindingBadgeClicked: root.bindingBadgeClicked(String(modelData.id || ""))
                            }

                            // 端口命中区：点击入口/出口即可开始或完成带端口的工艺连接。
                            // 可见圆点由底层 connectionCanvas 绘制；这里只承担命中与可发现性。
                            Rectangle {
                                z: 35
                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                                width: 12; height: 12; radius: 6
                                color: "transparent"
                                border.width: 1; border.color: HyTokens.textSecondary
                                ToolTip.visible: !!maIn.hovered
                                ToolTip.text: "入口端口 · 点击可连接或作为目标"
                                MouseArea {
                                    id: maIn; anchors.fill: parent; cursorShape: Qt.CrossCursor; hoverEnabled: true
                                    onClicked: {
                                        if (root.connectionSourceId) root.finishConnection(String(modelData.id || ""), "in")
                                        else root.beginConnection(String(modelData.id || ""), "in")
                                    }
                                }
                            }
                            Rectangle {
                                z: 35
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                width: 12; height: 12; radius: 6
                                color: "transparent"
                                border.width: 1; border.color: root.tokens.chartSeries1
                                ToolTip.visible: !!maOut.hovered
                                ToolTip.text: "出口端口 · 点击可作为连接起点"
                                MouseArea {
                                    id: maOut; anchors.fill: parent; cursorShape: Qt.CrossCursor; hoverEnabled: true
                                    onClicked: {
                                        if (root.connectionSourceId) root.finishConnection(String(modelData.id || ""), "out")
                                        else root.beginConnection(String(modelData.id || ""), "out")
                                    }
                                }
                            }

                            // #1177 C6：资产入口缺失时的诚实状态层——由编辑器统一绘制，
                            // 明确显示「预览未加载」与工业类型，杜绝纯白块冒充组件。
                            Rectangle {
                                anchors.fill: parent
                                anchors.bottomMargin: effectiveAsset ? 0 : 42
                                visible: !effectiveAsset || resolvedDesigner.length === 0
                                radius: 8
                                color: HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderStrong
                                Column {
                                    anchors.centerIn: parent
                                    spacing: 4
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: widgetCard.typeLabel
                                        color: HyTokens.textPrimary
                                        font.pixelSize: 13
                                        font.bold: true
                                        font.family: root.bodyFont
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "预览未加载 · 检查资产入口"
                                        color: HyTokens.stateWarning
                                        font.pixelSize: 10
                                        font.family: root.bodyFont
                                    }
                                }
                            }

                            // 非资产组件：原型 mock 形状（保持既有 4 类型轮询渲染）。
                            ColumnLayout {
                                anchors.centerIn: parent
                                visible: !effectiveAsset
                                spacing: 2
                                Text {
                                    text: String(modelData.displayLabel || modelData.label || "未命名图元")
                                    color: HyTokens.textPrimary
                                    font.pixelSize: 13
                                    font.bold: true
                                    font.family: root.bodyFont
                                }
                                // 设计态示例值：明确标注为示例，不冒充实时工况数据。
                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: (root.simulationPreviewEnabled && root.simulateValue)
                                        ? ("示例值 " + root.simulateValue(modelData.id, modelData.type)) : ""
                                    color: root.mutedInk
                                    font.pixelSize: 11
                                    font.family: root.bodyFont
                                    visible: text !== ""
                                }
                            }
                            // 图元上的 MOCK 调试角标已移除：数据来源由顶栏统一说明。

                            // #1177 模型创作 UI 打磨：来自 modelDefinition（按类型）/ modelInstances（按实例）的跳转高亮环。
                            Rectangle {
                                anchors.fill: parent
                                radius: 8
                                color: "transparent"
                                border.width: 3
                                border.color: tokens.pageWarningAmber
                                visible: root.isWidgetHighlighted(modelData)
                            }
                            // #1177 GUI 打磨：多选模式下被选中的实例高亮（accent 描边），供批量删除辨识。
                            Rectangle {
                                anchors.fill: parent
                                radius: 8
                                color: "transparent"
                                border.width: 2
                                border.color: tokens.pageAccentPrimary
                                visible: root.multiSelect && root.selectedWidgetIds.indexOf(modelData.id) >= 0
                            }

                            // 8 点缩放手柄（选中且非多选时显示）：拖动仅作视觉预览，
                            // 释放时经 applyWidgetGeometry 一次性提交（单条撤销记录）。
                            Repeater {
                                model: 8
                                delegate: Rectangle {
                                    objectName: "widgetResizeHandle"
                                    required property int index
                                    readonly property real nx: root._handleNX[index]
                                    readonly property real ny: root._handleNY[index]
                                    visible: !root.embeddedWorkbenchRenderer && root.selectedWidgetIndex === widgetCard.cardIndex && !root.multiSelect
                                    width: 8; height: 8; radius: 2; z: 30
                                    color: HyTokens.surfacePanel
                                    border.width: 1
                                    border.color: tokens.pageAccentPrimary
                                    x: nx * (widgetCard.width - width)
                                    y: ny * (widgetCard.height - height)

                                    property real startMX: 0
                                    property real startMY: 0
                                    property real startW: 0
                                    property real startH: 0
                                    property real startX: 0
                                    property real startY: 0

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: root._handleCursors[index]
                                        onPressed: function (mouse) {
                                            root.forceActiveFocus()
                                            const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                                            startMX = p.x
                                            startMY = p.y
                                            startW = widgetCard.width
                                            startH = widgetCard.height
                                            startX = widgetCard.x
                                            startY = widgetCard.y
                                        }
                                        onPositionChanged: function (mouse) {
                                            const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                                            const dx = p.x - startMX
                                            const dy = p.y - startMY
                                            let x = startX, y = startY, w = startW, h = startH
                                            if (nx === 1) w = startW + dx
                                            else if (nx === 0) { w = startW - dx; x = startX + dx }
                                            if (ny === 1) h = startH + dy
                                            else if (ny === 0) { h = startH - dy; y = startY + dy }
                                            // Shift + 角手柄：等比缩放（以变化更大的轴为准）
                                            if ((mouse.modifiers & Qt.ShiftModifier) && nx !== 0.5 && ny !== 0.5
                                                    && startW > 0 && startH > 0) {
                                                const ratio = startW / startH
                                                if (Math.abs(w - startW) >= Math.abs(h - startH)) h = w / ratio
                                                else w = h * ratio
                                                if (nx === 0) x = startX + (startW - w)
                                                if (ny === 0) y = startY + (startH - h)
                                            }
                                            w = Math.max(24, w)
                                            h = Math.max(16, h)
                                            if (nx === 0) x = startX + startW - w
                                            if (ny === 0) y = startY + startH - h
                                            widgetCard.width = w
                                            widgetCard.height = h
                                            widgetCard.x = x
                                            widgetCard.y = y
                                        }
                                        onReleased: {
                                            if (widgetCard.x !== startX || widgetCard.y !== startY
                                                    || widgetCard.width !== startW || widgetCard.height !== startH)
                                                root.applyWidgetGeometry(widgetCard.cardIndex, widgetCard.x, widgetCard.y,
                                                                         widgetCard.width, widgetCard.height)
                                        }
                                        onCanceled: {
                                            widgetCard.x = startX
                                            widgetCard.y = startY
                                            widgetCard.width = startW
                                            widgetCard.height = startH
                                        }
                                    }
                                }
                            }

                            // 右键专用命中层（位于左键拖拽层之上）：只接受右键，
                            // 避免把右键纳入拖拽区导致「右键拖动误移图元」。
                            MouseArea {
                                anchors.fill: parent
                                objectName: "widgetContextArea"
                                acceptedButtons: Qt.RightButton
                                z: 25
                                onPressed: function (mouse) {
                                    root.forceActiveFocus()
                                    root.setWidgetSelection([modelData.id], false)
                                    canvasContextMenu.popup()
                                    mouse.accepted = true
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                objectName: "widgetHitArea"
                                enabled: root.currentTool === "select" && !root.armedAsset
                                drag.target: root.multiSelect || groupGesture ? null : widgetCard
                                property real startX: 0
                                property real startY: 0
                                property real groupPressMouseX: 0
                                property real groupPressMouseY: 0
                                property bool groupGesture: false
                                onPressed: function (mouse) {
                                    startX = widgetCard.x
                                    startY = widgetCard.y
                                    root.forceActiveFocus()
                                    root.cancelGroupDrag()
                                    groupGesture = false
                                    // Connection and Shift selection are not movement gestures.
                                    if (root.connectionSourceId.length > 0) {
                                        root.finishConnection(String(modelData.id || ""))
                                        return
                                    }
                                    if (mouse.modifiers & Qt.ShiftModifier) {
                                        root.toggleWidgetSelected(modelData.id)
                                        return
                                    }
                                    // A normal press on a group selects and moves it as one unit.
                                    const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                                    if (root.beginGroupDrag(modelData.id)) {
                                        groupGesture = true
                                        groupPressMouseX = p.x
                                        groupPressMouseY = p.y
                                        root.draggingWidgetIndex = -1
                                    } else if (root.multiSelect) {
                                        root.toggleWidgetSelected(modelData.id)
                                    } else {
                                        root.setWidgetSelection([modelData.id], false)
                                        root.draggingWidgetIndex = index
                                    }
                                }
                                onPositionChanged: function (mouse) {
                                    if (!groupGesture) return
                                    // Use a fixed canvas coordinate system, not coordinates
                                    // relative to the delegate that is itself being translated.
                                    const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                                    root.previewGroupDrag(p.x - groupPressMouseX, p.y - groupPressMouseY)
                                }
                                onReleased: {
                                    root.draggingWidgetIndex = -1
                                    root.alignGuides = []
                                    if (groupGesture) {
                                        groupGesture = false
                                        root.finishGroupDrag()
                                        return
                                    }
                                    if (!root.multiSelect && (widgetCard.x !== startX || widgetCard.y !== startY))
                                        root.updateWidgetPos(index, widgetCard.x, widgetCard.y)
                                }
                                onCanceled: {
                                    root.draggingWidgetIndex = -1
                                    root.alignGuides = []
                                    if (groupGesture) {
                                        groupGesture = false
                                        root.cancelGroupDrag()
                                        return
                                    }
                                    widgetCard.x = startX
                                    widgetCard.y = startY
                                }
                            }
                        }
                    }
                }

                DropArea {
                    id: widgetDropArea
                    anchors.fill: parent
                    z: 2
                    keys: ["application/x-widget-component"]

                    onEntered: function(dragEvent) {
                        dragEvent.accepted = true
                    }

                    onDropped: function(dropEvent) {
                        if (dropEvent.keys.indexOf("application/x-widget-component") >= 0) {
                            var raw = dropEvent.getDataAsString("application/x-widget-component")
                            if (raw && raw.length > 0) {
                                try {
                                    const widgetInfo = JSON.parse(raw)
                                    if (!widgetInfo || typeof widgetInfo !== "object"
                                            || (!widgetInfo.fromAssetKit && !widgetInfo.type)) {
                                        root.showStatus("无法插入：组件数据无效")
                                        return
                                    }
                                    const dropX = Math.max(0, Math.round(dropEvent.x))
                                    const dropY = Math.max(0, Math.round(dropEvent.y))
                                    if (root.insertCanvasComponent(widgetInfo, dropX, dropY)) {
                                        root.armedAsset = null
                                        dropEvent.accept()
                                    }
                                } catch (error) {
                                    root.showStatus("无法插入：组件数据解析失败")
                                    console.warn("Canvas component drag payload rejected:", error)
                                }
                            }
                        }
                    }
                }

                // Explicit placement mode is above existing widgets so the
                // click is an insertion, not an accidental selection or drag.
                MouseArea {
                    anchors.fill: parent
                    z: 20
                    visible: !!root.armedAsset
                    acceptedButtons: Qt.LeftButton
                    cursorShape: Qt.CrossCursor
                    onClicked: function(mouse) {
                        root.placeArmedAsset(mouse.x, mouse.y)
                        root.forceActiveFocus()
                    }
                }

                // #1177 GUI 打磨：拖拽对齐辅助——与其它实例 / 页面中心对齐时显示对齐线（画布局部坐标，随缩放）。
                Repeater {
                    model: root.alignGuides
                    z: 10
                    delegate: Rectangle {
                        required property var modelData
                        color: tokens.pageAccentPrimary
                        x: modelData.orient === "v" ? modelData.pos - 0.5 : 0
                        y: modelData.orient === "h" ? modelData.pos - 0.5 : 0
                        width: modelData.orient === "v" ? 1 : canvasDropZone.width
                        height: modelData.orient === "h" ? 1 : canvasDropZone.height
                    }
                }
            }

            // 框选橡皮筋（画布坐标系，随缩放；不拦截鼠标）。
            Rectangle {
                objectName: "canvasMarquee"
                visible: root.marqueeRect !== null
                x: root.marqueeRect ? canvasDropZone.x + root.marqueeRect.x * canvasDropZone.scale : 0
                y: root.marqueeRect ? canvasDropZone.y + root.marqueeRect.y * canvasDropZone.scale : 0
                width: root.marqueeRect ? root.marqueeRect.w * canvasDropZone.scale : 0
                height: root.marqueeRect ? root.marqueeRect.h * canvasDropZone.scale : 0
                color: Qt.rgba(tokens.pageAccentPrimary.r, tokens.pageAccentPrimary.g,
                               tokens.pageAccentPrimary.b, 0.12)
                border.width: 1
                border.color: tokens.pageAccentPrimary
                z: 4
            }

            // 空白区域交互：平移（平移工具或中键）或框选（左键拖拽）。
            // canvasDropZone 整体 z:1 高于本层，图元与放置层优先；此处处理空白区。
            MouseArea {
                anchors.fill: parent
                objectName: "canvasBlankArea"
                z: 0
                acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                hoverEnabled: true
                cursorShape: root.currentTool === "pan" ? Qt.OpenHandCursor : Qt.CrossCursor
                property real lastX: 0
                property real lastY: 0
                property bool panning: false
                property bool banding: false
                property real bandX: 0
                property real bandY: 0

                onPressed: function (mouse) {
                    root.forceActiveFocus()   // 点击画布空白也把键盘焦点交还画布
                    if (root.currentTool === "pan" || mouse.button === Qt.MiddleButton) {
                        panning = true
                        root.fitMode = false
                        lastX = mouse.x
                        lastY = mouse.y
                        return
                    }
                    // 左键拖拽空白 = 框选
                    banding = true
                    lastX = mouse.x
                    lastY = mouse.y
                    const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                    bandX = p.x
                    bandY = p.y
                    root.marqueeRect = { x: p.x, y: p.y, w: 0, h: 0 }
                }

                onPositionChanged: function (mouse) {
                    if (panning) {
                        canvasPanX += mouse.x - lastX
                        canvasPanY += mouse.y - lastY
                        lastX = mouse.x
                        lastY = mouse.y
                        return
                    }
                    if (!banding) return
                    const p = mapToItem(root.canvasItemsLayerItem, mouse.x, mouse.y)
                    root.marqueeRect = {
                        x: Math.min(bandX, p.x),
                        y: Math.min(bandY, p.y),
                        w: Math.abs(p.x - bandX),
                        h: Math.abs(p.y - bandY)
                    }
                }

                onReleased: {
                    if (banding)
                        root.selectWidgetsInRect(root.marqueeRect)
                    banding = false
                    panning = false
                    root.marqueeRect = null
                }

                onCanceled: {
                    banding = false
                    panning = false
                    root.marqueeRect = null
                }
            }

            WheelHandler {
                target: null
                onWheel: function(event) {
                    if (event.angleDelta.y > 0) root.manualZoom(10)
                    else if (event.angleDelta.y < 0) root.manualZoom(-10)
                }
            }

            // 保存 / 打开统一由顶栏提供，画布内不再暴露重复的调试按钮。
            // 状态提示改为低调的浅色胶囊，不使用刺眼的绿色横幅。
            Rectangle {
                id: statusToast
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 12
                z: 20
                visible: root.statusVisible
                radius: 6
                height: 28
                width: statusToastLabel.width + 24
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: root.statusIsError ? HyTokens.stateCritical : HyTokens.borderStrong
                Text {
                    id: statusToastLabel
                    anchors.centerIn: parent
                    text: root.statusText
                    color: root.statusIsError ? HyTokens.stateCritical : HyTokens.textSecondary
                    font.pixelSize: 11
                    font.family: root.bodyFont
                }
            }

            Timer {
                id: statusTimer
                interval: 2600
                onTriggered: root.statusVisible = false
            }

            // 画布内浮动属性卡已移除：属性编辑统一由右侧检查器承担，
            // 避免同一功能出现两套 UI、重复的内部类型名与深色浮块。
            Item { id: propertiesCard; visible: false }
        }

        } // canvas and docked asset toolbox

        DesignerComponents.HyBottomPanel {
            Layout.fillWidth: true
            bottomPanelVisible: root.bottomPanelVisible
            activeBottomPanel: "logs"
            bottomPanelTitle: "日志"
            bottomPanelText: ""   // 无真实日志时由底面板显示诚实的空状态
            panelColor: root.panel
            panelSoftColor: panelAlt
            borderColor: root.border
            inkColor: root.ink
            mutedInkColor: root.mutedInk
            highlightColor: accent
            bodyFontFamily: root.bodyFont
            onHideRequested: root.toggleBottomPanelRequested()
        }
    }

    component CanvasButton: Button {
        id: canvasButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0
        contentItem: Text {
            text: canvasButton.text
            color: canvasButton.enabled ? tokens.colorTextPrimary : tokens.pageTextDim
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: bodyFont
            font.bold: true
        }
        background: Rectangle {
            radius: 10
            color: canvasButton.hovered ? Qt.lighter(panelAlt, 1.05) : panel
            border.width: 1
            border.color: canvasButton.enabled ? border : tokens.pageSurfaceRaised
        }
    }

    component DesignerOverviewReplica: Item {
        id: scene
        property color inkColor: tokens.pageTextPrimary
        property color mutedInkColor: tokens.pageTextSecondary
        property color panelColor: tokens.pageSurfaceDeep
        property color panelAltColor: tokens.pageSurfaceRaised
        property color panelSoftColor: tokens.pageSurfaceRaised
        property color borderColor: tokens.pageSurfacePanelRaised
        property color accentColor: tokens.pageAccentStrong
        property color highlightColor: tokens.pageAccentPrimary
        property string headingFontFamily: "Segoe UI"
        property string bodyFontFamily: "Segoe UI"
        property string monoFontFamily: "Cascadia Mono"

        Text {
            x: 690; y: 28
            // #1177 G2：画布标题绑定当前真实工程名，移除固定 PLC/HMI 演示标题。
            text: (root.projectName && root.projectName.length > 0) ? (root.projectName + " 总览") : "工程总览"
            color: scene.inkColor
            font.pixelSize: 34
            font.bold: true
            font.family: scene.headingFontFamily
        }

        Text { x: 52; y: 32; text: "HUAYAN TECHNOLOGY"; color: scene.highlightColor; font.pixelSize: 18; font.bold: true; font.family: scene.headingFontFamily }
        Text { x: 52; y: 58; text: "模型驱动工业应用平台 / Designer Preview"; color: scene.mutedInkColor; font.pixelSize: 14; font.family: scene.bodyFontFamily }
        Text { x: 1540; y: 34; text: "2026/06/24 10:24:36"; color: scene.inkColor; font.pixelSize: 18; font.family: scene.monoFontFamily }
        Text { x: 1540; y: 60; text: "当前用户：engineer"; color: scene.mutedInkColor; font.pixelSize: 14; font.family: scene.bodyFontFamily }

        StatusPanel { x: 56; y: 110; width: 300; height: 178; title: "系统状态" }
        ProductionPanel { x: 56; y: 306; width: 300; height: 190 }

        ConveyorBlock { x: 470; y: 165; width: 620; height: 92; title: "1#皮带机"; statusText: "运行"; statusColor: tokens.pageSuccess; speed: "2.35 m/s"; current: "56.3 A"; selected: true }
        ConveyorBlock { x: 600; y: 380; width: 640; height: 92; title: "2#皮带机"; statusText: "运行"; statusColor: tokens.pageSuccess; speed: "2.30 m/s"; current: "54.1 A" }
        ConveyorBlock { x: 470; y: 615; width: 650; height: 92; title: "3#皮带机"; statusText: "停止"; statusColor: tokens.colorDanger; speed: "0.00 m/s"; current: "0.0 A" }

        TransferNode { x: 1125; y: 155; title: "转载点1"; statusText: "运行"; statusColor: tokens.pageSuccess }
        TransferNode { x: 1280; y: 370; title: "转载点2"; statusText: "故障"; statusColor: tokens.pageWarning }
        TransferNode { x: 1150; y: 605; title: "转载点3"; statusText: "运行"; statusColor: tokens.pageSuccess }

        PumpRoom { x: 140; y: 770; width: 500; height: 190 }
        SiloPanel { x: 1340; y: 560; width: 300; height: 260 }

        CameraTag { x: 1030; y: 102; text: "摄像头1" }
        CameraTag { x: 1260; y: 320; text: "摄像头2" }
        CameraTag { x: 1030; y: 560; text: "摄像头3" }

        GlobalControls { x: 730; y: 860; width: 540; height: 90 }
    }

    component StatusPanel: Rectangle {
        id: panelRoot
        property string title: "系统状态"
        radius: 10
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.pageSurfacePanel
        Text { x: 16; y: 12; text: panelRoot.title; color: tokens.pageTextPrimary; font.pixelSize: 18; font.bold: true; font.family: root.headingFont }
        StatusRow { x: 16; y: 50; label: "系统运行"; value: "正常"; dotColor: tokens.pageSuccess }
        StatusRow { x: 16; y: 82; label: "总启/总停"; value: "已启用"; dotColor: tokens.pageSuccess }
        StatusRow { x: 16; y: 114; label: "故障"; value: "2"; dotColor: tokens.colorDanger }
        StatusRow { x: 16; y: 146; label: "报警"; value: "5"; dotColor: tokens.pageWarning }
    }

    component ProductionPanel: Rectangle {
        radius: 10
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.pageSurfacePanel
        Text { x: 16; y: 12; text: "生产统计"; color: tokens.pageTextPrimary; font.pixelSize: 18; font.bold: true; font.family: root.headingFont }
        MetricLine { x: 16; y: 54; label: "瞬时流量"; value: "1250.6 t/h" }
        MetricLine { x: 16; y: 86; label: "累计产量"; value: "12580.3 t" }
        MetricLine { x: 16; y: 118; label: "运行时间"; value: "236.5 h" }
        MetricLine { x: 16; y: 150; label: "平均带速"; value: "2.35 m/s" }
    }

    component ConveyorBlock: Item {
        id: conv
        property string title: "皮带机"
        property string statusText: "运行"
        property color statusColor: tokens.pageSuccess
        property string speed: "0.00 m/s"
        property string current: "0.0 A"
        property bool selected: false

        Rectangle { x: 0; y: 34; width: parent.width; height: 28; radius: 14; color: tokens.colorBorder; border.width: 2; border.color: tokens.pageTextMuted }
        Rectangle { x: 22; y: 42; width: parent.width - 44; height: 12; radius: 6; color: tokens.pageSurfaceDeep }
        Repeater { model: 9; Rectangle { required property int index; x: 48 + index * ((conv.width - 96) / 8); y: 25; width: 16; height: 46; radius: 8; color: tokens.pageTextDim; border.width: 1; border.color: tokens.pageTextSecondary } }
        Rectangle { x: 0; y: 18; width: 98; height: 58; radius: 8; color: tokens.colorBorderSoft; border.width: 1; border.color: tokens.pageAccentPrimary; Text { anchors.centerIn: parent; text: "M"; color: tokens.pageWarning; font.pixelSize: 24; font.bold: true } }
        Rectangle { x: 110; y: -10; width: 118; height: 28; radius: 6; color: tokens.pageSurfaceRaised; border.width: 1; border.color: tokens.pageAccentPrimary; Text { anchors.centerIn: parent; text: conv.title; color: tokens.pageTextPrimary; font.pixelSize: 14; font.bold: true; font.family: root.bodyFont } }
        Rectangle { x: 238; y: -10; width: 72; height: 28; radius: 14; color: conv.statusColor; opacity: 0.9; Text { anchors.centerIn: parent; text: conv.statusText; color: tokens.pageSurfaceDeep; font.pixelSize: 13; font.bold: true } }
        Text { x: 322; y: -6; text: "带速 " + conv.speed; color: tokens.pageAccentLight; font.pixelSize: 14; font.family: root.monoFont }
        Text { x: 452; y: -6; text: "电流 " + conv.current; color: tokens.pageAccentLight; font.pixelSize: 14; font.family: root.monoFont }
        Rectangle { visible: conv.selected; x: -10; y: -18; width: conv.width + 20; height: conv.height + 30; color: "transparent"; border.width: 2; border.color: tokens.pageAccentPrimary }
        Repeater { visible: conv.selected; model: 8; Rectangle { required property int index; width: 10; height: 10; color: tokens.pageAccentPrimary; border.width: 1; border.color: tokens.pageTextPrimary; x: index % 3 === 0 ? -15 : (index % 3 === 1 ? conv.width / 2 - 5 : conv.width + 5); y: index < 3 ? -23 : (index < 6 ? conv.height / 2 - 5 : conv.height + 8) } }
    }

    component TransferNode: Rectangle {
        id: tn
        property string title: "转载点"
        property string statusText: "运行"
        property color statusColor: tokens.pageSuccess
        width: 160; height: 110; radius: 12
        color: tokens.pageSurfaceRaised; border.width: 1; border.color: tokens.pageSurfacePanel
        Rectangle { x: 18; y: 38; width: 124; height: 26; radius: 4; color: tokens.colorBorder }
        Rectangle { x: 52; y: 66; width: 56; height: 28; radius: 4; color: tokens.pageSurfacePanel }
        Text { anchors.horizontalCenter: parent.horizontalCenter; y: 10; text: tn.title; color: tokens.pageTextPrimary; font.pixelSize: 14; font.bold: true; font.family: root.bodyFont }
        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; y: 82; width: 72; height: 22; radius: 11; color: tn.statusColor; Text { anchors.centerIn: parent; text: tn.statusText; color: tokens.pageSurfaceDeep; font.pixelSize: 12; font.bold: true } }
    }

    component PumpRoom: Rectangle {
        radius: 12
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.pageSurfacePanel
        Text { x: 18; y: 14; text: "水泵房"; color: tokens.pageTextPrimary; font.pixelSize: 18; font.bold: true; font.family: root.headingFont }
        PumpUnit { x: 28; y: 62; title: "水泵1"; status: "运行"; pressure: "0.42 MPa"; current: "12.4 A"; statusColor: tokens.pageSuccess }
        PumpUnit { x: 260; y: 62; title: "水泵2"; status: "停止"; pressure: "0.00 MPa"; current: "0.0 A"; statusColor: tokens.colorDanger }
    }

    component PumpUnit: Rectangle {
        id: pump
        property string title: "水泵"
        property string status: "运行"
        property string pressure: "0.00 MPa"
        property string current: "0.0 A"
        property color statusColor: tokens.pageSuccess
        width: 200; height: 98; radius: 10
        color: tokens.pageSurfaceRaised; border.width: 1; border.color: tokens.pageSurfacePanel
        Rectangle { x: 16; y: 26; width: 48; height: 48; radius: 24; color: tokens.pageSurfacePanel; border.width: 2; border.color: tokens.pageSuccessSoft; Text { anchors.centerIn: parent; text: "P"; color: tokens.pageTextPrimary; font.pixelSize: 22; font.bold: true } }
        Text { x: 78; y: 16; text: pump.title; color: tokens.pageTextPrimary; font.pixelSize: 14; font.bold: true }
        Text { x: 78; y: 40; text: pump.pressure; color: tokens.pageAccentLight; font.pixelSize: 12; font.family: root.monoFont }
        Text { x: 78; y: 61; text: pump.current; color: tokens.pageAccentLight; font.pixelSize: 12; font.family: root.monoFont }
        Rectangle { x: 138; y: 16; width: 48; height: 22; radius: 11; color: pump.statusColor; Text { anchors.centerIn: parent; text: pump.status; color: tokens.pageSurfaceDeep; font.pixelSize: 11; font.bold: true } }
    }

    component SiloPanel: Rectangle {
        radius: 12
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.pageSurfacePanel
        Text { x: 18; y: 14; text: "煤仓料位"; color: tokens.pageTextPrimary; font.pixelSize: 18; font.bold: true; font.family: root.headingFont }
        Rectangle { x: 86; y: 58; width: 128; height: 150; radius: 10; color: tokens.colorBorder; border.width: 2; border.color: tokens.pageTextSecondary }
        Rectangle { x: 92; y: 124; width: 116; height: 78; radius: 8; color: tokens.colorBorder }
        Text { x: 92; y: 220; text: "料位 3.25 m"; color: tokens.pageAccentLight; font.pixelSize: 18; font.bold: true; font.family: root.monoFont }
    }

    component CameraTag: Rectangle {
        id: cam
        property string text: "摄像头"
        width: 110; height: 34; radius: 17
        color: tokens.pageSurfaceRaised; border.width: 1; border.color: tokens.pageAccentPrimary
        Text { x: 12; anchors.verticalCenter: parent.verticalCenter; text: "◉"; color: tokens.pageAccentPrimary; font.pixelSize: 13 }
        Text { x: 34; anchors.verticalCenter: parent.verticalCenter; text: cam.text; color: tokens.pageTextPrimary; font.pixelSize: 12; font.family: root.bodyFont }
    }

    component GlobalControls: Rectangle {
        radius: 14
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.pageSurfacePanel
        Text { x: 18; y: 12; text: "系统控制"; color: tokens.pageTextPrimary; font.pixelSize: 16; font.bold: true }
        ControlButton { x: 24; y: 44; label: "启动系统"; fillColor: tokens.pageSuccess }
        ControlButton { x: 152; y: 44; label: "停止系统"; fillColor: tokens.colorDanger }
        ControlButton { x: 280; y: 44; label: "故障复位"; fillColor: tokens.pageAccentPrimary }
        ControlButton { x: 408; y: 44; label: "消音"; fillColor: tokens.pageTextDim }
    }

    component ControlButton: Rectangle {
        id: cb
        property string label: "按钮"
        property color fillColor: tokens.pageAccentPrimary
        width: 104; height: 34; radius: 6
        color: cb.fillColor
        Text { anchors.centerIn: parent; text: cb.label; color: tokens.pageSurfaceDeep; font.pixelSize: 13; font.bold: true; font.family: root.bodyFont }
    }

    component StatusRow: Item {
        id: rowRoot
        property string label: ""
        property string value: ""
        property color dotColor: tokens.pageSuccess
        width: 260; height: 24
        Rectangle { x: 0; y: 7; width: 10; height: 10; radius: 5; color: rowRoot.dotColor }
        Text { x: 20; y: 2; text: rowRoot.label; color: tokens.pageTextSecondary; font.pixelSize: 13; font.family: root.bodyFont }
        Text { x: 168; y: 2; text: rowRoot.value; color: tokens.pageTextPrimary; font.pixelSize: 13; font.bold: true; font.family: root.bodyFont }
    }

    component MetricLine: Item {
        id: metric
        property string label: ""
        property string value: ""
        width: 260; height: 24
        Text { x: 0; y: 2; text: metric.label; color: tokens.pageTextSecondary; font.pixelSize: 13; font.family: root.bodyFont }
        Text { x: 120; y: 2; text: metric.value; color: tokens.pageAccentLight; font.pixelSize: 13; font.bold: true; font.family: root.monoFont }
    }

    Dialog {
        id: kitInsertDialog
        objectName: "canvasKitInsertDialog"
        title: "插入资产套件"
        modal: true
        anchors.centerIn: parent
        width: Math.min(460, Math.max(280, root.width - 40))
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: root.pendingKitRequest ? String(root.pendingKitRequest.kit.name || "") : ""
                font.bold: true
                wrapMode: Text.WordWrap
            }
            Label { text: "实例名称（独立点位前缀）" }
            TextField {
                id: kitInstanceName
                objectName: "canvasKitInstanceName"
                Layout.fillWidth: true
                selectByMouse: true
                maximumLength: 80
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: {
                    const kit = root.pendingKitRequest ? root.pendingKitRequest.kit : {}
                    const components = root.readList(kit.componentIds, "kit.componentIds").value
                    const tags = root.readList(kit.tagTemplates, "kit.tagTemplates").value
                    return components.length + " 个组件，" + tags.length + " 个独立待配置点位\n"
                        + tags.map(function(t) { return String(t.id || "") + "  " + String(t.unit || "") }).join("\n")
                }
                color: HyTokens.textSecondary
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "不会自动复用同名点位或接通现场数据。含未明确映射的绑定、告警或趋势模板的套件暂不开放整组插入。"
                color: HyTokens.textSecondary
            }
        }
        onAccepted: root.commitCanvasKit()
        onRejected: root.pendingKitRequest = null
    }

    Dialog {
        id: deletePageConfirm
        title: "删除工程画面"
        modal: true
        anchors.centerIn: parent
        standardButtons: Dialog.Yes | Dialog.No
        contentItem: Label {
            id: deletePageConfirmLabel
            text: "确定删除当前画面及其全部对象？删除后将立即更新当前工程；保存前不会写入磁盘，且不能通过画布撤销恢复该页面。"
            wrapMode: Text.WordWrap
            color: HyTokens.textPrimary
            font.family: HyTokens.fontFamily
        }
        onRejected: root.pendingDeleteRequest = ({})
        onAccepted: root.deleteCanvasPage()
    }

    // #1177 资产复用垂直打通：画布「Insert」打开构件库选择器（复用 HyComponentLibraryPanel，
    // 数据源回退到 widgetFactory.availableWidgets() 真实构件目录），双击构件即按真实 widgetInfo
    // 插入画布——把 library 构件库与 canvas 画布在产品中连成「浏览→挑选→落位」的闭环
    // （此前 library 与 canvas 互斥页面，跨页拖拽不可行，构件库被孤立；此选择器是落点）。
    // 注：用普通 Item 模态遮罩 + 居中面板，而非 Popup——qmllint 对 Popup 显式 x/y/width/height
    // 会判 Quick.layout-positioning，且 Popup.CloseOnOutsideClick 等枚举值会误报 missing-property；
    // 该覆盖层置于 root 直接子项（与 ColumnLayout 同级），避免被误判为布局托管。
    Item {
        id: libraryOverlay
        objectName: "libraryOverlay"
        anchors.fill: parent
        visible: false
        Rectangle {
            anchors.fill: parent
            color: "#80000000"
            MouseArea { anchors.fill: parent; onClicked: libraryOverlay.visible = false }
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            Item { Layout.fillWidth: true; Layout.fillHeight: true }
            Rectangle {
                id: libraryPanel
                Layout.preferredWidth: Math.max(360, Math.min(760, libraryOverlay.width - 80))
                Layout.preferredHeight: Math.max(320, Math.min(540, libraryOverlay.height - 80))
                radius: 12
                color: root.panel
                border.width: 1
                border.color: root.border
                DesignerComponents.HyComponentLibraryPanel {
                    objectName: "libraryPanelContent"
                    anchors.fill: parent
                    compact: root.width < 620
                    onPlacementRequested: function(info) {
                        libraryOverlay.visible = false
                        root.armAsset(info)
                    }
                    assetComponents: root.toolboxComponents
                    assetKits: root.toolboxKits
                    onDoubleClicked: function(widgetType, displayName, widgetInfo) {
                        if (!root.hasProject) {
                            root.showStatus("请先打开或新建工程，再插入组件")
                            return
                        }
                        const cx = Math.max(0, Math.round(canvasDropZone.width / 2 - 80))
                        const cy = Math.max(0, Math.round(canvasDropZone.height / 2 - 50))
                        if (root.insertCanvasComponent(widgetInfo, cx, cy))
                            libraryOverlay.visible = false
                    }
                    onKitDoubleClicked: function(kitInfo) {
                        if (!root.hasProject) {
                            root.showStatus("请先打开或新建工程，再插入套件")
                            return
                        }
                        const cx = Math.max(0, Math.round(canvasDropZone.width / 2 - 160))
                        const cy = Math.max(0, Math.round(canvasDropZone.height / 2 - 100))
                        // Keep the library visible on missing/invalid kit
                        // dependencies so the user can choose another asset.
                        if (root.insertCanvasComponent(kitInfo, cx, cy))
                            libraryOverlay.visible = false
                    }
                }
            }
            Item { Layout.fillWidth: true; Layout.fillHeight: true }
        }
    }
}