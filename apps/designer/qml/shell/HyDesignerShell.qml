pragma ComponentBehavior: Bound

import QtQuick
import "../app/DesignerWorkbench.js" as Workbench
import "../app/DesignerCatalogs.js" as Catalogs
import "qrc:/apps/common/qml/components/presentation/HyModernPresentation.js" as ModernPresentation
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as ModernStatusSemantics
import "../app/DesignerRecentProjects.js" as Recent
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import QtQuick.Dialogs
import QtCore
import Huayan.DesignSystem 1.0
import "DesignerIntents.js" as Intents
import "../workspaces" as Workspaces
import "../components" as DesignerComponents

ApplicationWindow {
    id: root
    objectName: "HyDesignerShell"

    // 初始尺寸只设一次，不把 width/height 绑定成常量：否则原生窗口被外部 resize
    // （如低分辨率证据的 --geometry）后，QML 绑定会把逻辑宽度拉回 1920，导致
    // root.width < 1500 的窄屏适配永不触发、顶栏命令被裁切。
    // 硬物理底线只防止窗口塌成不可用；真实逻辑工作区下限由 main.cpp 按屏幕
    // availableGeometry + frameMargins 动态设置（高 DPI/小屏可低于设计稿 1280x720）。
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: "Huayan Designer"
    color: HyTokens.surfaceCanvas
    // Actual Basic Controls (including dialogs and menus) share the same
    // effective application roles as custom primitives. No ProjectDocument
    // presentation.theme writes are performed for desktop preferences.
    readonly property var desktopAppearance: typeof designerAppearance !== "undefined" ? designerAppearance : null
    palette.window: HyTokens.surfaceCanvas
    palette.windowText: HyTokens.textPrimary
    palette.base: HyTokens.surfacePanel
    palette.alternateBase: HyTokens.surfacePanelAlt
    palette.text: HyTokens.textPrimary
    palette.button: HyTokens.surfacePanelAlt
    palette.buttonText: HyTokens.textPrimary
    palette.highlight: HyTokens.selectionBackground
    palette.highlightedText: HyTokens.selectionText
    palette.placeholderText: HyTokens.textSecondary
    palette.mid: HyTokens.borderStrong
    palette.toolTipBase: HyTokens.surfaceElevated
    palette.toolTipText: HyTokens.textPrimary
    // #1177 P0-B：进程退出前保护——存在未保存修改且未获准关闭时，拦截关闭并弹出 保存/放弃/取消 确认。
    onClosing: function(close) {
        if (!root._allowClose && root.currentProject && root.currentProject.projectId && root.projectDirty) {
            close.accepted = false
            root.openConfirm = { active: true, action: "exit", filePath: "", label: "" }
        }
    }

    readonly property int workspaceCount: 7
    readonly property int pageCount: 23
    // 工作台布局：中央编辑优先；资源和检查器均有最小可用宽度，窄屏切换而非挤成细条。
    readonly property int activityBarWidth: root.width < 1000 ? 56 : 72
    readonly property int activityButtonSize: root.width < 1000 ? 48 : 60
    readonly property int activityRowHeight: root.height < 620 ? 46 : 58
    readonly property bool compactHeader: root.width < 1160
    property int contextTreeWidth: 248
    property int inspectorWidth: 320
    property bool contextPanelExpanded: true
    readonly property int centerMinWidth: root.width < 1000 ? 320 : 480
    readonly property int sideBudget: Math.max(0, root.width - root.activityBarWidth - root.centerMinWidth)
    readonly property bool inspectorRequested: root.workbench.shell.inspector.visible && root.sideBudget >= 240
    readonly property bool contextRequested: root.workbench.shell.contextPanel.visible && root.contextPanelExpanded
    readonly property int effectiveContextWidth: contextRequested && root.sideBudget >= 180
        && (!inspectorRequested || root.sideBudget >= 460)
        ? Math.min(root.contextTreeWidth, root.sideBudget - (inspectorRequested ? 280 : 0)) : 0
    readonly property int effectiveInspectorWidth: inspectorRequested
        ? Math.min(root.inspectorWidth, root.sideBudget - root.effectiveContextWidth) : 0
    readonly property int problemsHeight: Math.max(120, Math.min(220, Math.floor(root.height * 0.24)))
    // 业务语义判断集中在此，避免界面层继续散落原型路由号。
    readonly property string canvasPageKey: Intents.PAGES.canvas
    readonly property string validationPageKey: Intents.PAGES.validation
    readonly property bool canvasActive: activePageId === root.canvasPageKey
    readonly property bool validationActive: activePageId === root.validationPageKey
    // 资源树删除按钮指向的真实当前画面：由画布页签权威投影，随页签切换刷新。
    // 普通属性而非绑定：pageHost.item 在组件构造期尚未创建，绑定会在加载时抛 ReferenceError。
    property string activeScreenId: ""

    function currentCanvasOutline() {
        const empty = { projectId: "", screenId: "", title: "", items: [] }
        const pid = String((root.currentProject || {}).projectId || "")
        if (!root.projectReady || !root.canvasActive || !pid) return empty
        const c = root.inspectorCanvas()
        if (!c || String(c.projectId || "") !== pid) return empty
        const page = (c._loadedPages || [])[c.currentPageIndex]
        const sid = String((page || {}).id || "")
        if (!sid) return empty
        const widgets = c.canvasWidgets || []
        const ids = c.selectedWidgetIds || []
        const rows = []
        for (let i = 0; i < widgets.length; ++i) {
            const w = widgets[i]
            if (!w || !w.id) continue
            const id = String(w.id)
            rows.push({ projectId: pid, screenId: sid, id: id,
                        label: String(w.displayLabel || w.label || "未命名图元"),
                        selected: c.multiSelect ? ids.indexOf(id) >= 0 : c.selectedWidgetIndex === i })
        }
        return ({ projectId: pid, screenId: sid, title: String(page.title || page.name || page.label || "当前画面"), items: rows })
    }
    function selectCanvasOutlineWidget(projectId, screenId, widgetId) {
        const current = root.currentCanvasOutline()
        if (!projectId || !screenId || !widgetId || current.projectId !== projectId || current.screenId !== screenId)
            return false
        const c = root.inspectorCanvas()
        if (!c) return false
        const ws = c.canvasWidgets || []
        let index = -1
        for (let i = 0; i < ws.length; ++i) {
            if (ws[i] && String(ws[i].id || "") === widgetId) {
                if (index >= 0) return false
                index = i
            }
        }
        if (index < 0) return false
        const selectionKey = "setWidgetSelection"
        if (typeof c[selectionKey] === "function") {
            c[selectionKey]([widgetId], false)
        } else {
            c.multiSelect = false
            c.selectedWidgetIds = []
            c.selectedWidgetIndex = index
            c.applyWidgetSelection()
        }
        return true
    }
    function refreshActiveScreenId() {
        const canvas = pageHost.item
        if (!canvas || !canvasActive) { root.activeScreenId = ""; return }
        const pages = canvas._loadedPages || []
        const idx = canvas.currentPageIndex
        root.activeScreenId = (idx >= 0 && idx < pages.length) ? String(pages[idx].id || "") : ""
    }
    // 权威的跨页成员表现引用投影，只读；P20 隔离模拟从同一事实派生，不复制 bindingModels。
    readonly property var memberPresentationRefs: (function () {
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        if (!ctrl || typeof ctrl.editingMemberPresentationRefs !== "function") return []
        // 显式读取修订与工程身份建立绑定依赖，编辑或切换工程时重新解析。
        const revision = ctrl.editingRevision
        const projectId = String((root.currentProject || {}).projectId || "")
        const refs = ctrl.editingMemberPresentationRefs() || []
        const connections = (typeof ctrl.editingMeasurementConnections === "function")
            ? ctrl.editingMeasurementConnections() : []
        const byId = {}
        for (let i = 0; i < connections.length; ++i)
            byId[String(connections[i].id || "")] = connections[i]
        return refs.map(function (r) {
            const c = byId[String(r.connectionId || "")] || {}
            return {
                id: String(r.id || ""), pageId: String(r.pageId || ""),
                widgetId: String(r.widgetId || ""), widgetTitle: String(r.widgetTitle || ""),
                connectionId: String(r.connectionId || ""),
                targetProperty: String(r.targetProperty || ""),
                status: String(r.status || ""),
                projectId: projectId, revision: revision,
                pointId: String((c.source || {}).pointId || ""),
                objectInstanceId: String((c.target || {}).objectInstanceId || ""),
                memberId: String((c.target || {}).memberId || "")
            }
        })
    })()
    // Preview consumes the same all-page, read-only binding projection as
    // validation; unlike lastCanvasWidgets this is independent of visited tabs.
    readonly property string previewIdentityBlockReason: root.ambiguousBindingOverlayId()
        ? "跨画面重复图元身份存在未定位的绑定编辑，隔离预览已拒绝。" : ""
    readonly property var previewProjectProjection: {
        const rev = root.currentEditingRevision()
        const bindingRev = root.bindingEditRevision
        return root.buildValidationDocument() || ({})
    }
    readonly property int previewBindingCount: {
        const project = root.previewProjectProjection.project || {}
        let count = 0
        for (const page of root.asNativeArray(project.pages)) {
            for (const item of root.asNativeArray(page.items)) {
                count += root.asNativeArray(item.bindingModels).filter(function (b) {
                    return b && b.enabled !== false && b.sourceRef && b.targetProperty
                }).length
            }
        }
        count += root.asNativeArray(root.memberPresentationRefs).filter(function (ref) {
            return ref && ref.pointId && ref.connectionId && ref.status !== "disabled"
        }).length
        return count
    }
    // 唯一工作台 ViewModel：所有区域的状态、命令、视图规则和预览资格都从这里读取。
    // 真实事实仍由 Shell/Controller 持有；这里只做纯派生，不创建第二份工程事实。
    readonly property var workbench: Workbench.derive({
        project: root.currentProject || {},
        projectReady: root.projectReady,
        projectDirty: root.projectDirty,
        projectFilePath: root.currentProjectFilePath,
        projectFileName: String(root.currentProjectFilePath || "").replace(/\\/g, "/").split("/").pop(),
        validationErrors: root.validationErrors || [],
        validationWarnings: root.validationWarnings || [],
        validationRan: root.validationRan,
        validationStale: root.validationStale,
        validationTime: root.validationTime,
        pageCount: root.overviewPageCount,
        elementCount: root.overviewElementCount,
        tagCount: root.overviewTagCount,
        objectBindings: root.objectBindings || {},
        memberPresentationRefs: root.memberPresentationRefs || [],
        previewBindingCount: root.previewBindingCount,
        activePageId: root.activePageId,
        workspaceCount: root.workspaceCount,
        problemsVisible: root.problemsVisible,
        inspectorExpanded: root.inspectorExpanded,
        editorHasInspector: root.canvasActive || root.activePageId === "modelBrowser"
            || root.activePageId === "modelDefinition" || root.activePageId === "modelInstances",
        inspectorHasSelection: root.canvasActive
            ? String(root.selectedObjectId || "").length > 0
            : ((root.contextSelection && root.contextSelection.fields) ? root.contextSelection.fields.length > 0 : false),
        welcomeFocus: (root.activePageId === "welcome" || root.activePageId === "projectNew") && !root.projectReady
    })

    // 兼容既有页面/测试读取路径；值全部来自唯一模型。
    readonly property bool welcomeFocus: root.workbench.view.welcomeFocus
    readonly property var lifecycle: root.workbench.lifecycle
    readonly property bool lifecycleCanSave: root.workbench.commands.canSave
    readonly property bool lifecycleCanValidate: root.workbench.commands.canValidate
    readonly property bool lifecycleCanPreview: root.workbench.commands.canPreview
    readonly property bool lifecycleCanPublish: root.workbench.commands.canPublish

    function executeLifecycleAction(action) {
        if (action === "save") return root.saveActivePage()
        if (action === "validation") {
            root.runValidation()
            root.problemsVisible = (root.validationErrors.length > 0 || root.validationWarnings.length > 0)
            return true
        }
        if (action === "preview" && root.workbench.commands.canPreview) return root.navigateTo("preview")
        if (action === "publish" && root.workbench.commands.canPublish) return root.navigateTo("publish")
        if (action === "canvas") return root.navigateTo("screen.canvas")
        if (action === "bindings") return root.navigateTo("bindings")
        return root.navigateTo("project.entry")
    }

    // Follow actual width until the engineer explicitly toggles the inspector.
    property bool inspectorExpanded: width >= 1240
    property string activeWorkspaceId: "project"
    // 画面工作区子模式：browse / presentationDefinition / presentationInstances。
    property string libraryMode: "browse"
    // #1177 #1：启动进入 welcome（启动与项目选择），不自动进入项目驾驶舱（projectOverview）；
    // 无显式启动参数且不打开工程时，用户停留在 welcome 选择界面。
    property string activePageId: "welcome"
    // 原型设计流：library 组件库双击组件 → 记录待放置组件名，跳转 canvas 后由 pageHost.onLoaded 注入到画布本地模型。
    property string pendingCanvasWidgetLabel: ""
    // #1177 模型创作 UI 打磨：modelDefinition（按类型）/ modelInstances（按实例）跳转 canvas 时携带的高亮线索，注入到画布本地模型。
    property string pendingHighlightType: ""
    property string pendingHighlightWidgetId: ""
    // #1177 GUI 打磨：modelInstances「删除某类型的全部实例」跳转 canvas 时携带的待删除类型线索（载入后由 canvas 应用）。
    property string pendingDeleteType: ""
    // #1177 GUI 打磨：当前选中的可复用类型（跨页持久），供 modelInstances 高亮其 where-used 分组、canvas 高亮其实例，
    // 实现「类型→实例实时联动」。与 pendingHighlight* 不同：本属性不被导航清理，跨页保持。
    property string selectedComponentType: ""

    // 画面资源的新建/删除归资源区；真实命令仍由画布调用 ProjectDocumentController。
    function requestCreateScreen() {
        if (!root.projectReady) return false
        root.navigateTo("screen.canvas", {})
        Qt.callLater(function () {
            const canvas = pageHost.item
            if (canvas && typeof canvas.createCanvasPage === "function") canvas.createCanvasPage()
        })
        return true
    }
    // 待删画面请求绑定「工程身份 + 目标画面 id + 预期修订」，由 selectPendingCanvasPage
    // 在目标成为当前画面后才交给画布确认，避免按当前页签误删其它画面（负责人复核项）。
    property var pendingScreenDelete: ({})

    function requestDeleteScreen(pageId) {
        if (!root.projectReady || !pageId) return false
        const ctrl = projectDocumentController
        const targetId = String(pageId)
        const pages = root.realProjectPages || []
        let label = ""
        let found = false
        for (let i = 0; i < pages.length; ++i) {
            if (String(pages[i].id || "") === targetId) { label = pages[i].label || targetId; found = true; break }
        }
        if (!found) {
            root.showStatus("删除画面失败：目标画面不属于当前工程")
            return false
        }
        if (pages.length <= 1) {
            root.showStatus("无法删除画面：必须保留至少一个工程画面")
            return false
        }
        root.pendingScreenDelete = {
            projectId: String((root.currentProject || {}).projectId || ""),
            pageId: targetId,
            label: label,
            revision: ctrl && ctrl.hasEditingSession ? ctrl.editingRevision : -1
        }
        root.pendingCanvasPageId = targetId
        root.navigateTo("screen.canvas", { screenId: targetId })
        return true
    }
    // 复制画面图元的诚实提示：保留原绑定不等于创建了新的设备对象实例。
    function guideDuplicatedWidget(widgetId) {
        root.activeInspectorTab = "binding"
        root.pendingHighlightWidgetId = String(widgetId || "")
        root.showStatus("已复制图元：新图元仍引用原设备点位。请在右侧绑定页逐项改绑或新建本设备点位；此操作不创建新的设备对象实例。")
    }
    // #1177 U1：真正打开/创建单一 canonical 工程（接入已有 projectDocumentController），
    // 不以跳到驾驶舱代替。生产 Shell 此前完全未接控制器；本属性承载当前工程会话。
    property var currentProject: ({})
    property bool projectReady: false
    // #1177 P0-B：当前工程被打开/加载时的真实源文件路径（外部打开=被打开路径；保存后=AppData projectFilePath）。
    // 画布 loadCanvasLayout 优先从此路径读取，避免回到 AppData 稳定路径导致外部打开的工程画布加载失败。
    property string currentProjectFilePath: ""
    // #1177 闭环：真实最近工程列表（来自 projectDocumentController.listProjects），供 welcome「继续开发」选择，
    // 替换此前硬编码 mock；QML 不得各自建长期工程副本，recent 列表由唯一控制器权威提供。
    property var realRecentProjects: []
    // Product screenshot evidence runs under the actual Qt GUI, but must not
    // export another user's recent-project names from this Windows profile.
    // This flag only hides recents in capture mode; persisted history and
    // ordinary welcome behavior remain completely unchanged.
    property bool captureReviewMode: false
    // #1177 包 C：projectStructure/dataSources 真实工程结构（画面与数据源），由控制器权威载入，不缓存假事实。
    property var realProjectPages: []
    // Shell 唯一资源树消费的四类工业业务对象（对象类型/实例、应用定义/实例）。
    property var modelObjects: []
    // 任务 B：projectOverview 概览事实——全部来自当前工程 ProjectDocument 权威，不用最后访问的画布快照代替。
    property int overviewPageCount: 0
    property int overviewElementCount: 0
    readonly property int overviewTagCount: root.projectTags.length
    property string overviewEntryPageId: ""
    property string overviewEntryPageTitle: ""
    // 最近保存时间：projectModifiedAt 来自 canonical 投影（agentId/project 修改时间），无可靠事实时为空。
    readonly property string overviewSavedAt: root.projectModifiedAt || ""
    property string pendingCanvasPageId: ""
    property string pendingCanvasWidgetId: ""
    // 跨页往返只保留临时 UI 状态：手动视口与未提交参数输入，不写进工程权威。
    property var canvasViewState: ({})
    function captureCanvasViewState() {
        const c = root.inspectorCanvas()
        if (!c) return
        root.canvasViewState = {
            zoom: Number(c.canvasZoom || 100),
            panX: Number(c.canvasPanX || 0),
            panY: Number(c.canvasPanY || 0),
            fitMode: !!c.fitMode
        }
    }
    function restoreCanvasViewState() {
        const s = root.canvasViewState || {}
        const c = root.inspectorCanvas()
        if (!c || !(Number(s.zoom) > 0)) return
        c.fitMode = !!s.fitMode
        c.canvasZoom = Number(s.zoom)
        c.canvasPanX = Number(s.panX || 0)
        c.canvasPanY = Number(s.panY || 0)
    }
    property var parameterInputDrafts: ({})
    property string _parameterDraftProjectId: ""
    onCurrentProjectChanged: {
        const pid = String((root.currentProject || {}).projectId || "")
        if (pid === root._parameterDraftProjectId) return
        root._parameterDraftProjectId = pid
        root.parameterInputDrafts = ({})
        root.connectionEditDrafts = ({})
    }
    function parameterDraftKey(objectId) {
        return String((root.currentProject || {}).projectId || "") + "|" + String(objectId || "")
    }
    function saveParameterInputDraft(objectId, values) {
        const id = String(objectId || "")
        if (!id) return
        const drafts = Object.assign({}, root.parameterInputDrafts)
        const key = root.parameterDraftKey(id)
        const v = values || {}
        if (Object.keys(v).length > 0) drafts[key] = Object.assign({}, v)
        else delete drafts[key]
        root.parameterInputDrafts = drafts
    }
    function parameterInputDraft(objectId) {
        const drafts = root.parameterInputDrafts || {}
        const d = drafts[root.parameterDraftKey(objectId)]
        return d ? Object.assign({}, d) : ({})
    }
    // 成员连接配置弹窗的未提交输入同样只属于当前编辑会话，不写工程权威。
    property var connectionEditDrafts: ({})
    function saveConnectionEditDraft(connectionId, context, sourceId, tagPath) {
        const id = String(connectionId || "")
        if (!id || !root.projectReady) return
        const drafts = Object.assign({}, root.connectionEditDrafts)
        const key = root.parameterDraftKey(id)
        if (!context || !context.connectionId) delete drafts[key]
        else drafts[key] = {
            context: Object.assign({}, context),
            sourceId: String(sourceId || ""),
            tagPath: String(tagPath || "")
        }
        root.connectionEditDrafts = drafts
    }
    function connectionEditDraft(connectionId) {
        const drafts = root.connectionEditDrafts || {}
        const d = drafts[root.parameterDraftKey(connectionId)]
        return d ? Object.assign({}, d) : ({})
    }
    function clearConnectionEditDraft(connectionId) {
        root.saveConnectionEditDraft(connectionId, {}, "", "")
    }
    // 兼容入口：旧调用方仍传工程画面 id；内部语义已改为领域意图。
    function openCanvasScreen(pageId) {
        return root.navigateTo("screen.canvas", { screenId: pageId })
    }
    // 领域导航：业务代码表达用户目的与上下文；Pxx 仅由 Intents 适配为兼容路由键。
    function navigateTo(intent, context) {
        const target = Intents.resolve(intent, context)
        if (!target) {
            root.showStatus("无法定位目标：" + String(intent || ""))
            return false
        }
        const canvasPage = Intents.PAGES.canvas
        if (target.pageId === canvasPage && !root.projectReady) return false
        if (target.pageId === canvasPage && target.screenId) {
            root.pendingCanvasPageId = String(target.screenId)
            if (target.widgetId) {
                root.pendingHighlightWidgetId = String(target.widgetId)
                root.pendingCanvasWidgetId = String(target.widgetId)
                root.selectedObjectId = String(target.widgetId)
            }
            if (target.inspectorTab) root.activeInspectorTab = String(target.inspectorTab)
            root.activatePage(canvasPage)
            Qt.callLater(root.selectPendingCanvasPage)
            return true
        }
        if (target.pageId === "bindings" && target.widgetId)
            return root.openCanvasBindingEditor(String(target.widgetId))
        if (target.widgetId) root.selectedObjectId = String(target.widgetId)
        if (target.inspectorTab) root.activeInspectorTab = String(target.inspectorTab)
        if (target.libraryMode) root.libraryMode = String(target.libraryMode)
        if (target.newConnection) {
            const objectId = String(target.parentId || "")
            root.selectedIndustrialObjectId = objectId
            if (target.applicationId) root.selectedApplicationId = String(target.applicationId)
            if (objectId) root.requestConnectionFocus("", objectId)
            const ok = root.activatePage(target.pageId)
            if (ok && objectId) Qt.callLater(function () { root.consumeConnectionFocus(pageHost.item) })
            return ok
        }
        if (target.section && target.objectId)
            root.requestModelSection(String(target.section), String(target.objectId), "")
        // 对象级领域意图统一走类型化会话转移，不让导航裸切页面而丢失对象身份。
        if (target.objectId) {
            const kind = String(target.kind || "")
            if (kind === "connection" && target.parentId)
                root.selectedIndustrialObjectId = String(target.parentId)
            return root.activateObjectTabWithFocus(kind, target.objectId, target.pageId,
                                          String(target.title || (target.kind === "point" ? root.objectDisplayName("point", target.objectId) : target.objectId)),
                                          String(target.parentId || ""), !!target.focusOnly)
        }
        return root.activatePage(target.pageId)
    }
    function selectPendingCanvasPage() {
        const canvasPage = Intents.PAGES.canvas
        if (!root.pendingCanvasPageId || root.activePageId !== canvasPage) return
        const canvas = pageHost.item
        const applyPageIndexKey = "applyPageIndex"
        if (!canvas || typeof canvas[applyPageIndexKey] !== "function") return
        // Resolve against the visible canvas projection, not the shell's possibly
        // earlier cache. Loader may have instantiated the canvas before its document.
        if (String(canvas.projectId || "") !== String((root.currentProject || {}).projectId || "")) return
        const pages = canvas._loadedPages || []
        const wantedId = String(root.pendingCanvasPageId)
        let matched = false
        for (let i = 0; i < pages.length; ++i) {
            if (String(pages[i].id || "") === wantedId) {
                canvas[applyPageIndexKey](i)
                if (Number(canvas.currentPageIndex) !== i) return
                root.pendingCanvasPageId = ""
                root.refreshActiveScreenId()
                matched = true
                break
            }
        }
        // 删除请求：只有目标画面确实成为当前页签后才交给画布确认；目标失效则拒绝并清理。
        const del = root.pendingScreenDelete || {}
        if (del.pageId) {
            if (matched && del.pageId === wantedId
                    && typeof canvas.requestDeleteCanvasPage === "function") {
                canvas.requestDeleteCanvasPage(del)
            } else {
                root.showStatus("删除画面失败：目标画面已失效或上下文已变化，已取消")
            }
            root.pendingScreenDelete = ({})
        }
        // 画面、视口及选中身份须在同一导航动作中恢复：立即选中之前恢复
        // 用户手动视口，否则选中已就绪但视口仍是初始 fit，出现跳动及错误就绪状态。
        if (matched) root.restoreCanvasViewState()
        // applyPageIndex 会重建 widget 选择态；对象定位必须在其完成之后再恢复。
        if (matched && root.pendingCanvasWidgetId) {
            root.selectWidgetWhenReady(root.pendingCanvasWidgetId, wantedId, 20)
            root.pendingCanvasWidgetId = ""
        }
        // 页面切换可能再次触发视口适配，选择恢复后再确认一次手动视口。
        if (matched) Qt.callLater(root.restoreCanvasViewState)
    }
    // 最近工程的「继续编辑」：只持久化导航上下文（工作区页/画面/选中对象），
    // 工程事实仍由 ProjectDocumentController 单独持有，QML 不建第二份工程权威。
    // 恢复策略随单次打开请求（openConfirm.restoreContext）传递，不使用跨调用残留标志。
    Settings {
        id: workContextSettings
        category: "Designer.WorkContext"
        property string byProject: ""
    }
    // 最近工程真实最后访问时间（仅本地 UI 记录，不作为工程事实源）。
    Settings {
        id: recentAccessSettings
        category: "Designer.RecentProjects"
        property string lastAccessByProject: ""
    }
    property var recentProbeCache: Object.create(null)
    property var recentProbeQueue: []
    property var recentMetadata: []
    property int recentProbeGeneration: 0
    property bool recentProbeLoading: false
    readonly property int recentProbeBatchSize: 16
    function recentDefaultPath(id) {
        return projectDocumentController && typeof projectDocumentController.recentProjectDefaultPath === "function"
            ? projectDocumentController.recentProjectDefaultPath(id) : ""
    }
    function recentCachedAvailability(path) {
        return Recent.cachedAvailability(root.recentProbeCache, path, Qt.platform.os === "windows")
    }
    function projectRecentRows() {
        root.realRecentProjects = Recent.rows(root.recentMetadata, root.readRecentHistory(), root.recentProbeCache,
                                             root.recentDefaultPath, Qt.platform.os === "windows")
    }
    function startRecentProbeBatch() {
        if (!projectDocumentController || typeof projectDocumentController.requestRecentFileProbes !== "function") {
            root.recentProbeLoading = false
            return
        }
        const batch = root.recentProbeQueue.slice(0, root.recentProbeBatchSize)
        root.recentProbeQueue = root.recentProbeQueue.slice(root.recentProbeBatchSize)
        // Empty batch invalidates prior generation without scheduling work.
        projectDocumentController.requestRecentFileProbes(root.recentProbeGeneration, batch)
        root.recentProbeLoading = batch.length > 0
    }
    function prioritizeRecentProbes(query, mode) {
        const matches = Recent.filteredRows(root.realRecentProjects, query, mode, Qt.platform.os === "windows")
        root.recentProbeQueue = Recent.prioritizePaths(root.recentProbeQueue, matches, Qt.platform.os === "windows")
    }
    Timer {
        interval: 50
        repeat: true
        running: root.recentProbeLoading
        onTriggered: {
            const reply = projectDocumentController.takeRecentFileProbes()
            if (!reply || Number(reply.generation) !== root.recentProbeGeneration) return
            if (reply.results && reply.results.length > 0) {
                Recent.mergeProbeResults(root.recentProbeCache, root.recentProbeGeneration, reply, Qt.platform.os === "windows")
                root.projectRecentRows()
            }
            if (!reply.active) {
                if (root.recentProbeQueue.length > 0) root.startRecentProbeBatch()
                else root.recentProbeLoading = false
            }
        }
    }
    function recentPathExists(path) {
        return projectDocumentController && typeof projectDocumentController.recentFileAvailability === "function"
            ? projectDocumentController.recentFileAvailability(path) : null
    }
    function readRecentHistory() {
        return Recent.parseHistory(recentAccessSettings.lastAccessByProject, root.recentDefaultPath,
                                   root.recentCachedAvailability, Qt.platform.os === "windows")
    }
    function recordProjectAccess(projectId, projectName, filePath) {
        const history = root.readRecentHistory()
        if (Recent.recordAccess(history, projectId, projectName, filePath, Date.now(), Qt.platform.os === "windows"))
            recentAccessSettings.lastAccessByProject = JSON.stringify(history)
    }
    function setRecentFavorite(recordKey, selected) {
        const history = root.readRecentHistory()
        if (!Recent.favorite(history, recordKey, selected)) return false
        recentAccessSettings.lastAccessByProject = JSON.stringify(history)
        // A favorite toggle changes only navigation metadata; avoid restarting I/O.
        root.projectRecentRows()
        return true
    }
    function removeMissingRecent(recordKey) {
        const history = root.readRecentHistory()
        const cur = root.currentProject || {}
        const activeKey = Recent.recordKey(cur.projectId, root.currentProjectFilePath, Qt.platform.os === "windows")
        if (!Recent.removeMissing(history, recordKey, root.recentPathExists, activeKey)) {
            root.refreshRecentProjects()
            return false
        }
        recentAccessSettings.lastAccessByProject = JSON.stringify(history)
        root.projectRecentRows()
        return true
    }
    function currentScreenId() {
        const canvas = pageHost.item
        const pageIndexKey = "currentPageIndex"
        if (!canvas || typeof canvas[pageIndexKey] !== "number") return ""
        const pages = root._loadedPages || []
        const idx = canvas[pageIndexKey]
        return (idx >= 0 && idx < pages.length && pages[idx]) ? String(pages[idx].id || "") : ""
    }
    function rememberWorkContext() {
        if (!root.projectReady || !root.currentProject || !root.currentProject.projectId) return
        let map = {}
        try { map = JSON.parse(workContextSettings.byProject || "{}") } catch (e) { map = {} }
        // 仅写同路径可证明的导航上下文；裸ID历史无法区分副本，不盲目迁移。
        if (!root.currentProjectFilePath) return
        const key = Recent.recordKey(root.currentProject.projectId, root.currentProjectFilePath, Qt.platform.os === "windows")
        map[key] = {
            routeId: String(root.activePageId || ""),
            screenId: root.currentScreenId(),
            widgetId: String(root.selectedObjectId || "")
        }
        workContextSettings.byProject = JSON.stringify(map)
    }
    // 画布是异步 Loader：选中重试必须按时间等待，不能在同一事件循环里用 callLater 空转。
    Timer {
        id: selectionRetryTimer
        interval: 80
        repeat: true
        property string pendingWidgetId: ""
        property string pendingPageId: ""
        property string pendingProjectId: ""
        property int attemptsLeft: 0
        function clear() {
            stop()
            pendingWidgetId = ""
            pendingPageId = ""
            pendingProjectId = ""
            attemptsLeft = 0
        }
        function attempt() {
            const canvas = root.inspectorCanvas()
            const pages = canvas ? (canvas._loadedPages || []) : []
            const page = canvas ? pages[canvas.currentPageIndex] : null
            // Never let a delayed selection land on another project/page with an
            // equal widget name. User navigation away invalidates the request.
            if (!canvas || root.activePageId !== Intents.PAGES.canvas
                    || String((root.currentProject || {}).projectId || "") !== pendingProjectId
                    || !page || String(page.id || "") !== pendingPageId) {
                clear()
                return
            }
            if (root.selectWidgetById(pendingWidgetId) || --attemptsLeft <= 0) clear()
        }
        onTriggered: attempt()
        function schedule(id, pageId, attempts) {
            clear()
            pendingWidgetId = String(id || "")
            pendingPageId = String(pageId || "")
            pendingProjectId = String((root.currentProject || {}).projectId || "")
            attemptsLeft = Math.max(0, attempts || 0)
            if (!pendingWidgetId || !pendingPageId || !pendingProjectId || attemptsLeft <= 0) {
                clear()
                return
            }
            // When the correct canvas is already loaded, select synchronously.
            // A bounded retry is reserved for pending layout/render work.
            attempt()
            if (attemptsLeft > 0) start()
        }
    }
    function selectWidgetWhenReady(id, pageId, tries) {
        selectionRetryTimer.schedule(id, pageId, tries)
    }
    function restoreWorkContext(projectId) {
        if (!projectId) return false
        let map = {}
        try { map = JSON.parse(workContextSettings.byProject || "{}") } catch (e) { return false }
        if (!root.currentProjectFilePath) return false
        const ctx = map[Recent.recordKey(projectId, root.currentProjectFilePath, Qt.platform.os === "windows")]
        if (!ctx) return false
        return root.navigateTo("workContext.restore", {
            intent: ctx.intent || "",
            // 旧设置可能仍含 legacyPageId/pageId；DesignerIntents.resolve 单点归一化读取。
            routeId: ctx.routeId || ctx.legacyPageId || ctx.pageId || "",
            screenId: ctx.screenId || "",
            widgetId: ctx.widgetId || ""
        })
    }
    property var realDataSources: []
    // #1177 闭环：记录画布已载入的工程身份；仅当工程身份变化时才自动从 .hy 载入画布，
    // 避免每次进入 canvas 都冲掉内存未保存编辑（破坏 U2 共享身份），同时保证「重开核对」恢复几何/绑定。
    property string _canvasLoadedProjectId: ""
    // #1177 P0-B #4：打开工程前的快照（失败回滚用）与待敲定的新工程身份。
    property var _preOpen: null
    property var _pendingProject: null
    // #1177 P0-B Task1：当前工程是否存在未保存修改；切换工程时据此触发 保存/放弃/取消 确认。
    property bool projectDirty: false
    // 部署目标（presentation slot 的项目级事实，与 theme/resolution 同类）：
    // 由 HyProjectPanel Target 下拉框编辑，随保存写入 canonical，重开读回；不另建事实源。
    // projectTarget 是【显示值】：工程未指定 Target 时也显示 "Designer" 便于用户选择。
    // projectTargetExplicit 才是【是否可写回】：仅当工程已有合法 target 或用户在界面明确
    // 选择过才为 true。false 时保存不携带 target，避免"只改别的字段"就向旧工程发明事实。
    property string projectTarget: "Designer"
    property bool projectTargetExplicit: false
    // 主题索引（presentation.theme.designerThemeIndex，整数）。theme 是结构化对象，
    // 保留同形读回/写回，不转成字符串。注意：三个主题名称目前没有真实运行时样式效果，
    // projectSettings 面板已明确标注，避免用户误认为修改会改变界面主题。
    property int projectThemeIndex: 0
    // 旧工程 theme 可能是字符串/数组/缺失。非结构化对象一律只读保留，不在普通保存中迁移。
    property bool projectThemeEditable: true
    // 仅用户在 projectSettings 真正切换过主题才为 true；未编辑时不向保存补丁携带 theme。
    property bool projectThemeEdited: false
    // projectSettings 只读工程资料的投影，来自唯一 Authority 的 canonical metadata；不另建事实源。
    property string projectDocumentVersion: ""
    property string projectDescription: ""
    property string projectCreatedAt: ""
    property string projectModifiedAt: ""
    // #1177 P0-B Task1/#4：最近一次打开失败的说明；成功打开时清空，用于验证「失败关闭」而非静默成功。
    property string lastOpenError: ""
    // #1177 P0-B Task1：打开冲突确认状态（保存/放弃/取消）。active=true 表示等待用户决定。
    // action ∈ {"open","new","exit"} 表示确认后待执行的动作；label 为面向用户的说明（目标文件/新工程名）。
    property var openConfirm: ({ active: false, action: "", filePath: "", label: "" })
    // #1177 P0-B：退出/新建保护的内部状态：允许关闭标志、退出已发起标志、真实退出开关（测试置 false 防误退）、待建工程名。
    property bool _allowClose: false
    property bool _exitRequested: false
    property bool allowRealQuit: true
    property string _pendingNewName: ""
    // 模板创建必须先获得未保存确认：确认前绝不调用会清空工业模型基线的 createProject。
    property string _pendingTemplateKey: ""
    property string _pendingTemplateName: ""

    // 已批准《Designer 信息架构与页面基线》：启动不自动选择或创建工程。
    // welcome 由用户明确选择「新建 / 继续 / 导入 / 示例」后才改变当前工程身份。
    // 这里仅初始化「无工程」真实状态，并投影本地工程列表供 welcome「继续开发」选择（不自动打开）。
    function ensureCurrentProject() {
        if (!projectDocumentController) return
        // #1177 #5：启动/重置时清空上一工程遗留的跨页状态，避免状态污染。
        root.currentProject = { projectId: "", name: "", status: "" }
        root.currentProjectFilePath = ""
        root.refreshProjectMetadata(null)
        root.projectReady = false
        root.projectDirty = false
        root._canvasLoadedProjectId = ""
        root.objectBindings = ({})
        root.projectTags = []
        root._loadedPages = []
        root._loadedPagesProjectId = ""
        root.realProjectPages = []
        root.realDataSources = []
        root.modelObjects = []
        root.overviewPageCount = 0
        root.overviewElementCount = 0
        root.overviewEntryPageId = ""
        root.overviewEntryPageTitle = ""
        root.selectedObjectId = ""
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        root.resetValidationState()
        root.openTabs = ["welcome"]
        root.objectTabs = []
        root.bindingDocumentGeneration += 1
        root.bindingEditorContext = null
        root.activeWorkspaceId = "project"
        root.refreshRecentProjects()
    }

    function closeCurrentProject() {
        if (projectDocumentController && projectDocumentController.hasEditingSession)
            projectDocumentController.endEditing()
        root.ensureCurrentProject()
        root.activatePage("welcome")
        root.showStatus("已关闭当前工程，返回项目入口")
    }

    function requestCloseCurrentProject() {
        if (!root.projectReady || !root.currentProject || !root.currentProject.projectId) {
            root.activatePage("welcome")
            return true
        }
        if (root.projectDirty) {
            root.openConfirm = { active: true, action: "close", filePath: "", label: "", needConfirm: true }
            return false
        }
        root.closeCurrentProject()
        return true
    }

    Component.onCompleted: {
        if (root.desktopAppearance) HyTheme.attachAppearance(root.desktopAppearance)
        // V06/P0：不在这里强制 1920x1080。真实初始几何由 main.cpp 按屏幕可用工作区
        // （正常启动）或 --geometry（取证参数）在 show 后设置，避免大屏外溢/小屏裁切。
        root.ensureCurrentProject()
    }
    property var _switchConnectedPages: []
    property string activeInspectorTab: "properties"
    // 全局上下文检查器：任何工作区的资源对象选择都投影到这里，第四层不再为画布专属。
    // 只承载只读事实（身份/类型/状态），编辑仍由各工作区的真实编辑器完成。
    property var contextSelection: ({})
    function setContextSelection(title, fields) {
        root.contextSelection = { title: String(title || ""), fields: (fields || []) }
    }
    function clearContextSelection() { root.contextSelection = ({}) }
    // I2：类型化选择身份。资源种类与 ID 分离，避免类型 ID 被画布当成图元 ID；
    // 旧 selectedObjectId/selectedApplicationId 保留为兼容读取入口，不新增第二持久化事实源。
    property var typedSelection: ({})
    function setTypedSelection(kind, objectId, parentId) {
        const pid = (root.currentProject && root.currentProject.projectId)
            ? String(root.currentProject.projectId) : ""
        // 无 Controller 上下文的预览/测试环境不得因未声明标识符中断会话恢复。
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        const rev = (ctrl && typeof ctrl.editingRevision === "number") ? ctrl.editingRevision : -1
        root.typedSelection = {
            projectId: pid, workspaceId: root.activeWorkspaceId,
            resourceKind: String(kind || ""), resourceId: String(objectId || ""),
            parentId: String(parentId || ""), revision: rev
        }
    }
    function clearTypedSelection() { root.typedSelection = ({}) }
    // 切换工作区/页面时清除上一对象的上下文，禁止用页面/工程概况填充占位冒充对象事实；
    // 第四层只在某工作区真正选中了资源对象并显示其实事时才展开内容。
    onActivePageIdChanged: {
        if (!root.canvasActive) root.clearContextSelection()
    }
    property string selectedObjectId: ""
    // 成员连接编辑使用工业对象身份；画布图元身份仍由 selectedObjectId 持有，两者不混用。
    property string selectedIndustrialObjectId: ""
    // 数据工作区的成员连接编辑器复用应用选择身份；模型工作区跳入时按稳定 ID 预选。
    property string selectedApplicationId: ""
    // 跨页连接定位请求：数据页创建/就绪后消费，避免只切页而未预选对象。
    property var pendingConnectionFocus: ({})
    function requestConnectionFocus(connectionId, objectId) {
        root.pendingConnectionFocus = ({})
        root.pendingConnectionFocus = {
            connectionId: String(connectionId || ""),
            objectId: String(objectId || "")
        }
    }
    function consumeConnectionFocus(page) {
        const req = root.pendingConnectionFocus || {}
        if (!req.objectId || !page || typeof page.focusConnection !== "function") return
        page.focusConnection(String(req.connectionId || ""), String(req.objectId || ""))
        root.pendingConnectionFocus = ({})
    }
    // #1177 F-11 模型页导航请求：跨页把「目标表单分区 + 待选中资源」带给模型定义/实例页。
    // 仅由用户显式导航动作写入；目标页在创建/属性变化时消费，绝不默认选中列表第一项。
    property string pendingModelSection: ""            // objectType|applicationDefinition|objectInstance|applicationInstance
    property string pendingModelObjectId: ""
    property string pendingModelApplicationId: ""
    function modelSectionFor(category) {
        if (category === "industrialObjectType") return "objectType"
        if (category === "industrialAppDefinition") return "applicationDefinition"
        if (category === "industrialObject") return "objectInstance"
        if (category === "industrialApp") return "applicationInstance"
        return ""
    }
    function requestModelSection(section, objectId, applicationId) {
        root.pendingModelSection = ""        // 先清空，保证同值重导航也触发属性变化
        root.pendingModelObjectId = String(objectId || "")
        root.pendingModelApplicationId = String(applicationId || "")
        root.pendingModelSection = String(section || "")
    }
    // 画布工业对象投影 → 工业实例/参数/应用角色：只传稳定 objectRef，
    // 复用资源树的对象会话入口，不把图元 id 或外壳状态复制成第二份对象事实。
    function openIndustrialObjectFromCanvas(widget) {
        const w = widget || root.activeInspectorWidget
        if (!w) return false
        const objectRef = String(w.objectRef || "")
        if (!objectRef) return false
        const title = String(w.objectName || w.displayLabel || objectRef)
        return root.navigateTo("model.instance.open", { objectId: objectRef, title: title })
    }
    // 既有单参数签名保持不变：卡片/历史入口只做分区聚焦与切页，不写工程。
    // QMetaObject::invokeMethod 按参数个数匹配，改成可选参数会破坏这些调用方。
    function openModelCategory(category) {
        const section = root.modelSectionFor(category)
        if (!section) return false
        root.requestModelSection(section, "", "")
        return root.activatePage((section === "objectType" || section === "applicationDefinition")
            ? "modelDefinition" : "modelInstances")
    }
    // 资源树显式 create/manage 意图：create 走同一会话的集合入口打开既有表单，
    // 不自动建立任何对象/连接；manage 复用上面的单参数路由语义。
    function openModelCategoryWithAction(category, action) {
        const section = root.modelSectionFor(category)
        if (!section || (action !== "create" && action !== "manage")) return false
        if (action === "manage") return root.openModelCategory(category)
        const targetPage = (section === "objectType" || section === "applicationDefinition")
            ? "modelDefinition" : "modelInstances"
        const ctrl = projectDocumentController
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession) return false
        const projectId = String((root.currentProject || {}).projectId || "")
        const path = String(root.currentProjectFilePath || "")
        if (!projectId || !path || String(((ctrl.editingDocument || {}).project || {}).projectId || "") !== projectId)
            return false
        const current = pageHost.item
        if (root.activePageId === "modelInstances" && current
                && typeof current.canBeginModelCreation === "function"
                && !current.canBeginModelCreation()) {
            root.showStatus("请先完成或取消当前复用/创建配置")
            return false
        }
        root.requestModelSection(section, "", "")
        if (!root.activatePageWithSession(targetPage, "collection")) return false
        if (targetPage !== "modelInstances") return true
        // Definition pages already focus their existing creation forms.
        // Instance creation is an explicit UI intent, never an engineering write.
        const item = pageHost.item
        if (!item || root.activePageId !== targetPage
                || String((root.currentProject || {}).projectId || "") !== projectId
                || String(root.currentProjectFilePath || "") !== path
                || !ctrl.hasEditingSession
                || String(((ctrl.editingDocument || {}).project || {}).projectId || "") !== projectId
                || typeof item.beginModelCreation !== "function") {
            root.showStatus("创建入口尚未就绪，请重新选择")
            return false
        }
        return item.beginModelCreation(section)
    }
    function openModelDefinitionSection(section) {
        root.requestModelSection(section, "", "")
        root.activatePage("modelDefinition")
    }
    // #1177 U2：跨页共享编辑对象身份（library 插入 → canvas 编辑 → tags/15 Tag/Binding 同一身份）。
    // 各页围绕同一 objectId 协作：selectedObjectId 持有当前选中身份，objectBindings 存该身份的 Tag 绑定。
    property var objectBindings: ({})            // objectId -> [ {sourceRef, targetProperty, sourcePath, fallbackValue}, ... ]
    // A dirty project can be edited again after validation. Track each explicit
    // overlay edit independently of the document revision and dirty boolean.
    property int bindingEditRevision: 0
    // #1177 ENG-P0/Fix-D：壳持有全部工程页面缓存（由画布在 load/save/切页时发布），
    // 使停留在 bindings 等页（画布被 Loader 销毁）时仍能经 commitProject 把 Binding 编辑合并落盘。
    property var _loadedPages: []
    // 只读、即时的全工程实例投影：modelDefinition/modelInstances 统计与定位必须来自当前编辑权威，
    // 不能拿最后一次进入 canvas 的画布快照冒充整个工程（含其它画面）。
    function projectModelInstances() {
        const cur = root.currentProject || {}
        const ctrl = projectDocumentController
        if (!root.projectReady || !cur.projectId || !ctrl || !ctrl.hasEditingSession) return []
        const doc = ctrl.editingDocument || {}
        const project = doc.project || {}
        if (String(project.projectId || "") !== String(cur.projectId)) return []
        const out = []
        const pages = project.pages || []
        for (let i = 0; i < pages.length; ++i) {
            const page = pages[i] || {}
            const pageId = String(page.id || "")
            if (!pageId) continue
            const items = page.items || []
            for (let j = 0; j < items.length; ++j) {
                const item = items[j]
                if (!item || !item.id) continue
                out.push(Object.assign({}, item, {
                    _pageId: pageId,
                    _pageTitle: String(page.title || pageId)
                }))
            }
        }
        return out
    }
    // #1177 P0-3：页面缓存所属工程身份；仅当与 currentProject.projectId 一致时才允许落盘，
    // 禁止把工程 A 的页面缓存写入工程 B。
    property string _loadedPagesProjectId: ""
    property string statusMessage: ""
    // 操作反馈是瞬时事件，不能长期覆盖统一工作台状态；5 秒后自动回到稳态。
    Timer {
        id: statusFeedbackTimer
        interval: 5000
        onTriggered: root.statusMessage = ""
    }
    function showStatus(msg) {
        root.statusMessage = (msg ? msg : "")
        if (root.statusMessage.length > 0) statusFeedbackTimer.restart()
        else statusFeedbackTimer.stop()
    }
    // projectSettings 只读信息的唯一刷新入口：从 Controller 的投影读取 canonical metadata，
    // 不在 QML 侧维护第二份工程事实。author 不在 canonical metadata 中，projectSettings 明确显示未记录。
    function refreshProjectMetadata(doc) {
        const p = (doc && doc.project) ? doc.project : ({})
        root.projectDocumentVersion = typeof p.schemaVersion === "string" ? p.schemaVersion : ""
        root.projectDescription = typeof p.description === "string" ? p.description : ""
        root.projectCreatedAt = p.createdAt === undefined ? "" : String(p.createdAt)
        root.projectModifiedAt = p.modifiedAt === undefined ? "" : String(p.modifiedAt)
    }
    property var selectedObjectBindableProperties: []   // 选中构件可绑定的运行态属性（资产 bindingModels 的 targetProperty 集合）
    property string selectedObjectLabel: ""
    property string pendingCanvasObjectId: ""    // library 插入生成的稳定对象身份，供 canvas 注入
    property var pendingCanvasWidgetInfo: ({})  // library 双击携带的资产组件信息（designerEntryUri 等），供 canvas 注入
    property var pendingCanvasKitInfo: ({})     // library 双击携带的资产套件信息（componentIds 等），供 canvas 注入
    // 左栏资产点击进入"点击画布放置"状态，不直接落位；Esc 取消不产生工程修改。
    property bool pendingCanvasArmPlacement: false
    property int _sharedObjectSeq: 0
    // #1177 模型创作：用户定义可复用类型集合版本号；library 库合并绑定依赖它，类型变化即重算。
    property int userCatalogVersion: 0
    // #1177 模型实例与影响（modelInstances）：画布载入/保存后发布的实例快照（来自 canvas 真实几何/继承信息）。
    property var lastCanvasWidgets: []

    // library 双击组件时调用：生成稳定 objectId，持有选中身份，记录待放置组件（含资产信息），跳转 canvas。
    function nextSharedObjectId() {
        // A page-local counter alone is unsafe across application restarts:
        // obj-1 may already exist in another saved page or in the current
        // unsaved canvas. Resolve against the active canonical authority and
        // every available live projection before reserving a new ID.
        const used = {}
        function visit(items) {
            if (!items || typeof items.length !== "number") return
            for (let i = 0; i < items.length; ++i) {
                const id = items[i] && items[i].id
                if (typeof id === "string" && id.length > 0) used[id] = true
            }
        }
        const doc = projectDocumentController
                    && projectDocumentController.hasEditingSession
            ? (projectDocumentController.editingDocument || {}) : {}
        const canonicalPages = (doc.project && doc.project.pages) || []
        for (let p = 0; p < canonicalPages.length; ++p)
            visit(canonicalPages[p] && canonicalPages[p].items)
        const pages = root._loadedPages || []
        for (let p = 0; p < pages.length; ++p)
            visit(pages[p] && pages[p].items)
        visit(root.lastCanvasWidgets)
        if (root.pendingCanvasObjectId) used[root.pendingCanvasObjectId] = true
        let oid = ""
        do {
            root._sharedObjectSeq += 1
            oid = "obj-" + root._sharedObjectSeq
        } while (used[oid])
        return oid
    }
    // 从模型对象实例出发放置图元：图元是工业对象在画面上的投影，携带
    // objectRef 与其对象成员引用，而不是从静态资产目录复制的空白卡片
    //（HY-ARCH-MODEL-DESIGN-001 §14.5.2 组件实例）。
    function placeObjectOnCanvas(objectId) {
        if (!projectDocumentController || !root.projectReady || !objectId) return false
        const objs = projectDocumentController.editingObjectInstances
            ? projectDocumentController.editingObjectInstances() : []
        let found = null
        for (let i = 0; i < objs.length; ++i) {
            if (objs[i] && objs[i].id === objectId) { found = objs[i]; break }
        }
        if (!found) {
            root.showStatus("对象实例不存在：" + objectId)
            return false
        }
        // 成员定义在对象类型上，实例只持有 typeRef（id+version）；按 typeRef
        // 解析类型再取 members，避免按对象名猜成员（§14.5.2）。
        const tr = found.typeRef || {}
        const types = projectDocumentController.editingObjectTypes
            ? projectDocumentController.editingObjectTypes() : []
        let resolvedType = null
        for (let i = 0; i < types.length; ++i) {
            const t = types[i]
            if (t && t.id === tr.id && t.version === tr.version) { resolvedType = t; break }
        }
        const members = ((resolvedType && resolvedType.members) || []).map(function (m) {
            return m && (m.id || m.name) ? String(m.id || m.name) : ""
        }).filter(function (n) { return n.length > 0 })
        const typeId = String(tr.id || found.typeId || "")
        // 对象类型不等于图元类型：不把 typeId 当 QML 组件名猜。用通用对象投影
        // 图元 + componentType=typeId，图元外观由用户后续选择，语义不冒充。
        const info = {
            type: "IndustrialObject",
            objectRef: String(found.id),
            objectName: String(found.name || found.id),
            objectTypeId: typeId,
            memberRefs: members,
            componentType: typeId
        }
        root.insertSharedWidget(info.type, info.objectName, info)
        return true
    }

    function insertSharedWidget(type, label, widgetInfo) {
        if (!projectDocumentController || !root.projectReady) return ""
        const oid = root.nextSharedObjectId()
        root.selectedObjectId = oid
        root.pendingCanvasObjectId = oid
        root.pendingCanvasWidgetLabel = label || type
        // Some valid library callers provide the selected type separately from
        // their optional asset metadata. Preserve that explicit user choice
        // across the Loader boundary; never let canvas rotate a random type.
        root.pendingCanvasWidgetInfo = Object.assign(
            { type: String(type || "") }, widgetInfo || {})
        root.navigateTo("screen.canvas", {})
        return oid
    }
    // 与组件库 normalizeAssetComponent/componentPayload 同构的正式组件载荷：
    // 左栏资产点击、库双击、拖放必须消费同一 id/版本/尺寸/资产标志，不另造简化 info。
    function catalogComponentPayload(entry) {
        const c = entry || {}
        const size = c.defaultSize || {}
        return {
            id: String(c.id || ""), assetId: String(c.id || ""),
            type: String(c.type || c.id || ""),
            displayName: String(c.name || c.displayName || c.type || c.id || ""),
            category: String(c.category || ""), description: String(c.description || ""),
            qmlTypeName: String(c.qmlTypeName || c.type || ""),
            name: String(c.type || c.id || ""),
            defaultSize: {
                width: Number(c.defaultWidth || size.width || 160),
                height: Number(c.defaultHeight || size.height || 100)
            },
            designerEntryUri: String(c.designerEntryUri || ""),
            runtimeEntryUri: String(c.runtimeEntryUri || ""),
            defaultProperties: c.defaultProperties || {},
            bindingModels: c.bindingModels || [],
            version: String(c.version || ""),
            catalogSource: "installed",
            fromAssetCatalog: true
        }
    }
    // 左栏资产视图的真实动作：按稳定资产 id 取正式组件投影并进入画布放置状态。
    function insertAssetById(assetId) {
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        if (!ctrl || !root.projectReady || typeof ctrl.assetCatalog !== "function") return ""
        const catalog = ctrl.assetCatalog()
        const comps = (catalog && catalog.components) ? catalog.components : []
        const matches = root.asNativeArray(comps).filter(function(c) {
            return c && String(c.id || "") === String(assetId || "")
        })
        if (matches.length !== 1) {
            root.showStatus("资产不存在或存在多个版本，请从资产库选择明确版本")
            return ""
        }
        {
            const payload = root.catalogComponentPayload(matches[0])
            // 放置状态不预创建工程对象，也不改 selectedObjectId/检查器；
            // 真正落位由画布点击通过唯一 insertCanvasComponent 完成。
            root.pendingCanvasWidgetLabel = payload.displayName
            root.pendingCanvasWidgetInfo = payload
            root.pendingCanvasObjectId = ""
            root.pendingCanvasArmPlacement = true
            root.navigateTo("screen.canvas", {})
            return payload.id
        }
    }
    // #1177 版本化模板：modelInstances「变更影响」升级某画布实例到类型当前定义时，记录待升级实例并跳 canvas，
    // 由 canvas 的 loadCanvasLayout 在载入后应用（避免跨页方法调用，qml-lint 友好）。
    property string pendingUpgradeWidgetId: ""
    // #1177 阶段 B（套件）：library 双击套件 → 记录待放置套件（componentIds），跳转 canvas，onLoaded 后由 canvas.addCanvasKit 展开。
    function insertSharedKit(kitInfo) {
        if (!projectDocumentController) return
        root.pendingCanvasKitInfo = kitInfo || {}
        root.navigateTo("screen.canvas", {})
    }
    // bindings 绑定编辑：把 (sourceRef 标签, targetProperty 构件属性) 绑到当前选中对象身份。
    // 形状与 HyIndustrialPumpRuntime 等 live 组件消费的 bindingModels 一致（{sourceRef, targetProperty}），
    // 同一 targetProperty 的用户绑定覆盖既有（去重），使画布组件按用户绑定显示 live 值。
    // #1177 ENG-P0：绑定编辑（增/改/解）后，把合并结果即时写回画布 widget 的 bindingModels，
    // 使画布在内存中即时反映编辑（GUI 立即可见），并让画布载入态与编辑投影保持一致。
    function syncWidgetBindingsToCanvas(oid) {
        const canvas = pageHost.item
        if (!canvas || !canvas.canvasWidgets) return
        const ws = canvas.canvasWidgets
        for (let i = 0; i < ws.length; ++i) {
            const w = ws[i]
            if (w && w.id === oid) {
                w.bindingModels = root.mergeBindingsForSave(w, root.objectBindings)
                return
            }
        }
    }
    // A member connection is an authored ENGINEERING reference, not a live
    // sourceRef tag binding. Keep the selected screen/object context intact.
    function bindingSourceOccupied(rows, property) {
        if (rows === undefined || rows === null) return false
        if (Array.isArray(rows) || typeof rows.length === "number") {
            for (let i = 0; i < rows.length; ++i) {
                const row = rows[i]
                if (!row || typeof row.targetProperty !== "string" || !row.targetProperty) return true
                if (row.targetProperty === property) return true
            }
            return false
        }
        if (typeof rows === "object")
            return Object.prototype.hasOwnProperty.call(rows, property)
        return true
    }

    function linkSelectedWidgetToMemberConnection(connectionId, targetProperty) {
        const ctrl = projectDocumentController
        const target = root.checkedBindingIdentity(root.bindingEditorTarget)
        const widgetId = target ? target.widgetId : ""
        const prop = String(targetProperty || "").trim()
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession || !widgetId || !prop
                || root.bindingPropertiesForTarget(root.bindingEditorTarget).indexOf(prop) < 0) {
            root.showStatus("请先选中画面组件及其显示属性")
            return false
        }
        const pageId = target.pageId
        const item = target.item
        if (item && ModernPresentation.identity(item.type, item.assetId)) {
            root.showStatus("新工业表现图元仅支持直接点位绑定，成员引用尚未启用")
            return false
        }
        if (!item || root.bindingSourceOccupied(item.bindingModels, prop)
                || root.bindingSourceOccupied(item.bindings, prop)
                || root.bindingSourceOccupied((root.objectBindings || {})[widgetId], prop)) {
            root.showStatus("该属性已有点位绑定，请先处理原绑定并保存工程。")
            return false
        }
        const authored = ctrl.attachEditingMemberToWidgetDraft(
            pageId, widgetId, prop, String(connectionId || ""), ctrl.editingRevision)
        if (!authored || !authored.id) {
            root.showStatus("成员关联失败：" + String(ctrl.lastError || "引用无效"))
            return false
        }
        root.projectDirty = true
        root.showStatus("已建立设计期成员引用；实际采集与 Runtime 展示尚未接通")
        return true
    }

    // Binding workspace selection is independent of the last visited canvas.
    // Resolve stable identity against the live document; never edit a detached
    // cache entry or create an overlay for a deleted/ambiguous object.
    // A normal navigation view never inherits a widget merely because the
    // canvas was visited earlier. The explicit editor target is scoped to the
    // current file, document, page and widget; the existing overlay still has
    // its original unique-widget requirement across the whole document.
    property var bindingEditorContext: null
    property int bindingDocumentGeneration: 0
    // Session-only forms, never engineering data or serialized preferences.
    property var bindingFormDrafts: ({})
    property int bindingFormDiscardEpoch: 0
    function forgetCurrentProjectBindingForms() {
        const pid = String((root.currentProject || {}).projectId || "")
        const path = String(root.currentProjectFilePath || "")
        if (!pid || !path) return
        // The epoch also rejects a late editor-destruction save of a form the
        // engineer has explicitly discarded.
        root.bindingFormDiscardEpoch += 1
        const drafts = Object.assign({}, root.bindingFormDrafts)
        for (const key of Object.keys(drafts)) {
            try {
                const parts = JSON.parse(key.endsWith("|point") ? key.slice(0, -6) : key)
                if (parts[0] === pid && parts[1] === path) delete drafts[key]
            } catch (e) {}
        }
        root.bindingFormDrafts = drafts
    }
    function rememberBindingForm(key, form) {
        if (!key) return
        const drafts = Object.assign({}, root.bindingFormDrafts)
        drafts[key] = form
        root.bindingFormDrafts = drafts
    }
    function forgetBindingForm(key) {
        if (!key || !root.bindingFormDrafts[key]) return
        const drafts = Object.assign({}, root.bindingFormDrafts)
        delete drafts[key]
        root.bindingFormDrafts = drafts
    }
    function clearBindingSelectionProjection() {
        root.selectedObjectId = ""
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        root.activeInspectorWidget = null
    }
    function bindingIdentityForWidget(widgetId) {
        const pid = String((root.currentProject || {}).projectId || "")
        const path = String(root.currentProjectFilePath || "")
        if (!pid || !path || !widgetId) return null
        const item = root.bindingItemForEditing(widgetId)
        if (!item || !item._pageId) return null
        const pageId = String(item._pageId)
        const wid = String(widgetId)
        const draftKey = JSON.stringify([pid, path, pageId, wid])
        return { projectId: pid, path: path, pageId: pageId, widgetId: wid,
            assetIdentity: JSON.stringify([String(item.assetId || ""), String(item.type || item.componentType || "")]),
            generation: root.bindingDocumentGeneration,
            draftKey: draftKey,
            key: JSON.stringify([root.bindingDocumentGeneration, draftKey]), item: item }
    }
    function checkedBindingIdentity(identity) {
        const current = identity ? root.bindingIdentityForWidget(identity.widgetId) : null
        return current && current.key === identity.key ? current : null
    }
    function resolveBindingEditorTarget() {
        let context = null
        if (root.canvasActive) {
            const canvas = root.inspectorCanvas()
            const widget = canvas ? canvas.selectedWidget : null
            if (!widget || canvas.multiSelect) return null
            const canonical = root.bindingIdentityForWidget(widget.id)
            if (!canonical || canonical.pageId !== root.currentScreenId()) return null
            return Object.assign({}, canonical, {
                properties: canvas.bindingTargetsForWidget(widget),
                label: String(widget.displayLabel || widget.label || widget.id || "")
            })
        } else if (root.activePageId === "bindings" || root.activePageId === "tags") {
            context = root.bindingEditorContext
        }
        const canonical = root.checkedBindingIdentity(context)
        return canonical && context.assetIdentity === canonical.assetIdentity
            ? Object.assign({}, context, canonical) : null
    }
    readonly property var bindingEditorTarget: root.resolveBindingEditorTarget()
    function bindingPropertiesForTarget(target) {
        const current = root.checkedBindingIdentity(target)
        if (!current) return []
        const decision = root.instancePropertyDecision(current.item)
        // Installed assets are resolved by exact source/id/version/type. Their
        // declared bindable properties do not depend on a transient canvas
        // list surviving save/reopen. Blocked metadata never grants new targets.
        const properties = decision.state === "verified"
            ? Catalogs.uniquePropertyRows(decision.properties).filter(function(d) { return d.bindable && !d.conflict }).map(function(d) { return d.id })
            : decision.state === "blocked" ? []
            : root.asNativeArray(target.properties).map(function (p) { return String(p || "") })
                .filter(function (p) { return p.length > 0 })
        // An existing formal binding may use a legacy property absent from the
        // current catalog. Only a real current binding row permits editing it.
        for (const row of root.bindingRowsForInstance(current.item)) {
            if (row.propertyName && properties.indexOf(row.propertyName) < 0)
                properties.push(row.propertyName)
        }
        const conflicting = root.inspectorPropertyRows(current.item).filter(function(d) { return d.conflict })
            .map(function(d) { return d.id })
        return properties.filter(function(p) { return conflicting.indexOf(p) < 0 })
    }
    readonly property var bindingEditorProperties: root.bindingPropertiesForTarget(root.bindingEditorTarget)
    function openCanvasBindingEditor(widgetId) {
        return root.openCanvasBindingDestination(widgetId, "bindings")
    }
    function openCanvasPointBinding(widgetId) {
        return root.openCanvasBindingDestination(widgetId, "tags")
    }
    function returnToBindingCanvas() {
        const target = root.bindingEditorTarget
        if (root.canvasActive || !target || root.activePageId !== "bindings"
                || !root.checkedBindingIdentity(target)) return false
        // The existing locate intent carries screen + widget identity;
        // screen.canvas intentionally only opens a page.
        return root.navigateTo("model.instance.locate", {screenId: target.pageId,
            widgetId: target.widgetId, inspectorTab: "properties"})
    }
    function openCanvasBindingDestination(widgetId, destination) {
        if (destination !== "bindings" && destination !== "tags") return false
        // Ordinary navigation has no target; only an explicit command on
        // the actually selected canvas widget can carry identity.
        const target = root.bindingEditorTarget
        if (!root.canvasActive || !target || target.widgetId !== String(widgetId || "")) {
            root.showStatus("请先在画面中选择要编辑绑定的图元")
            return false
        }
        if (destination === "tags" && root.bindingPropertiesForTarget(target).indexOf("value") < 0) {
            root.showStatus("该图元没有可用于点位快捷绑定的 value 属性，请使用绑定编辑器")
            return false
        }
        const context = Object.assign({}, target)
        delete context.item
        if (!root.activatePage(destination)) return false
        root.bindingEditorContext = context
        root.selectedObjectId = context.widgetId
        root.selectedObjectBindableProperties = context.properties
        root.selectedObjectLabel = context.label
        return true
    }
    function validateBindingEditorTarget(key) {
        const target = root.bindingEditorTarget
        if (!target || !key || target.key !== key) {
            root.showStatus("绑定目标已切换或不存在，请重新选择图元")
            return false
        }
        return true
    }
    function bindingItemForEditing(oid) {
        const matches = root.projectModelInstances().filter(function(item) {
            return String(item.id || "") === String(oid || "")
        })
        return matches.length === 1 ? matches[0] : null
    }
    // The document permits the same widget ID on different pages. The
    // historical editable overlay is keyed only by widget ID, so it is
    // admissible ONLY when that identity is unique across the entire project.
    // Duplicate widgets retain their own canonical page binding facts.
    function bindingIdentityCounts(pages) {
        const counts = new Map()
        const ctrl = projectDocumentController
        const authority = ctrl && ctrl.hasEditingSession ? (ctrl.editingDocument || {}).project : null
        for (const pg of root.asNativeArray(pages !== undefined ? pages : (authority || {}).pages)) {
            for (const item of root.asNativeArray(pg.items)) {
                const id = String(item.id || "")
                if (id) counts.set(id, (counts.get(id) || 0) + 1)
            }
        }
        return counts
    }
    readonly property var bindingIdentityIndex: root.bindingIdentityCounts()
    function bindingOverlayIdentityUnique(oid) {
        return (root.bindingIdentityIndex.get(String(oid || "")) || 0) <= 1
    }
    function ambiguousBindingOverlayId(pages) {
        const counts = root.bindingIdentityCounts(pages)
        for (const [id, count] of counts) {
            if (count > 1 && Object.prototype.hasOwnProperty.call(root.objectBindings || {}, id))
                return id
        }
        return ""
    }
    function bindingOverlayForItem(item) {
        if (!item) return []
        const existing = root.bindingOverlayIdentityUnique(item.id) ? (root.objectBindings || {})[item.id] : undefined
        return root.asNativeArray(existing === undefined ? item.bindings : existing)
    }
    function bindingRowsForItem(oid) {
        return root.bindingRowsForInstance(root.bindingItemForEditing(oid))
    }
    function bindingRowsForInstance(item) {
        if (!item) return []
        if (!root.bindingOverlayIdentityUnique(item.id)
                && Object.prototype.hasOwnProperty.call(root.objectBindings || {}, item.id)) return []
        const overlay = root.bindingOverlayForItem(item)
        // On an unvisited page the saved user overlay has not yet been
        // hydrated by mapItems; still project every real binding.
        const projection = Object.assign({}, root.objectBindings)
        projection[item.id] = overlay
        const fields = root.bindingFieldsForProjection(item, projection)
        return root.asNativeArray(fields.bindingModels).filter(function(b) {
            return b && b.targetProperty
        }).map(function(b) {
            const user = overlay.find(function(u) {
                return u && u.targetProperty === b.targetProperty
            })
            const opts = b.options || {}
            const fb = user && user.fallbackValue !== undefined ? user.fallbackValue
                : (opts.fallback !== undefined ? opts.fallback : opts.fallbackValue)
            return { propertyName: String(b.targetProperty),
                tag: String(b.sourceRef || ""), sourcePath: String(b.sourcePath || ""),
                fallback: fb === undefined || fb === null ? "" : String(fb),
                fallbackRaw: fb, enabled: b.enabled !== false,
                valueType: String(opts.valueType || (user && user.valueType) || ""),
                legacyBindingModel: !user }
        })
    }
    function bindTagToSelectedObject(sourceRef, targetProperty, sourcePath, fallbackValue) {
        const target = root.bindingEditorTarget
        if (!target) {
            root.showStatus("请先明确选择绑定目标")
            return false
        }
        const property = String(targetProperty || sourceRef || "")
        if (root.bindingPropertiesForTarget(target).indexOf(property) < 0) {
            root.showStatus("当前图元不存在该绑定属性，请重新选择")
            return false
        }
        return root.bindTagToWidget(target, sourceRef, targetProperty, sourcePath, fallbackValue)
    }
    function bindTagToWidget(identity, sourceRef, targetProperty, sourcePath, fallbackValue) {
        const target = root.checkedBindingIdentity(identity)
        if (!target || !sourceRef) {
            root.showStatus("绑定目标已失效，请重新选择")
            return false
        }
        if (root.projectTagNames().indexOf(String(sourceRef)) < 0) {
            root.showStatus("绑定失败：当前工程不存在点位 " + sourceRef)
            return false
        }
        // 兼容旧单参数调用（仅传 tag）：以 tag 名作为默认 targetProperty。
        const tgt = targetProperty || String(sourceRef)
        const item = target.item
        if (!item) {
            root.showStatus("绑定失败：所选图元已不存在或身份不唯一")
            return false
        }
        const modern = ModernPresentation.identity(item.type, item.assetId)
        if (modern) {
            const validTarget = modern.type === "IndustrialMetricReadout" ? ["value", "status"].indexOf(tgt) >= 0 : tgt === "state"
            if (!validTarget || (sourcePath && sourcePath !== "value")
                    || (fallbackValue !== undefined && fallbackValue !== "" && fallbackValue !== null)) {
                root.showStatus("新工业表现图元仅支持无回退值的直接点位绑定")
                return false
            }
            fallbackValue = undefined
        }
        if (root.bindingSourceOccupied(item.memberPresentationRefs, tgt)) {
            root.showStatus("该属性已关联模型成员，不能直接添加点位绑定。")
            return false
        }
        const prev = root.bindingOverlayForItem(item)
        const prevEntry = prev.find(function (b) { return b && b.targetProperty === tgt }) || null
        const filtered = prev.filter(function (b) { return !(b && b.targetProperty === tgt) })
        // #1177 P0-2：以既有条目为基底（保留未编辑配置：fallback/valueType/transform/enabled），
        // 仅覆盖调用方**显式传入**的字段；未传入（undefined）表示「字段未修改」，保留原值。
        // 禁止把空字符串当作「覆盖」写入，否则会抹掉既有数值 fallback 等配置。
        const entry = prevEntry ? Object.assign({}, prevEntry) : {}
        entry.sourceRef = sourceRef
        entry.targetProperty = tgt
        // An omitted path is not an explicit clear. Preserve the inherited
        // formal path on an existing binding; a new binding defaults to value.
        if (sourcePath !== undefined) entry.sourcePath = sourcePath
        // sourceRef was selected from the current project's real Tag catalog.
        entry.sourceType = "tag"
        // fallbackValue：仅当调用方显式提供（值 !== undefined）才覆盖；undefined 表示「字段未修改」保留原值，
        // 显式空串 "" 表示「用户明确清空」。三种情况：未修改/清空/设新值。
        if (fallbackValue !== undefined) entry.fallbackValue = fallbackValue
        filtered.push(entry)
        const all = Object.assign({}, root.objectBindings)
        all[target.widgetId] = filtered
        root.objectBindings = all
        root.bindingEditRevision += 1
        root.projectDirty = true   // #1177 P0-B Task1：bindings 绑定编辑产生未保存修改
        const oid = target.widgetId
        root.syncWidgetBindingsToCanvas(oid)
        // #3073 数据安全收口（任务二）：把本次赋值的 tp 纳入「已载入目标索引」(loadedBoundTps)，
        // 使同会话解绑能被正确识别为显式解绑（与载入时即属用户投影的 tp 同等处理），避免新增绑定
        // 解绑后误判为保留而复活。优先更新实时画布 widget；画布已销毁时回退到 _loadedPages 缓存项。
        if (tgt && typeof tgt === "string" && tgt.length > 0) {
            let synced = false
            const cv = pageHost.item
            if (cv && cv.canvasWidgets) {
                const ws = cv.canvasWidgets
                for (let i = 0; i < ws.length; ++i) {
                    const w = ws[i]
                    if (w && w.id === oid) {
                        const ltRaw = (w.loadedBoundTps && typeof w.loadedBoundTps.length === "number") ? w.loadedBoundTps : []
                        const lt = asNativeArray(ltRaw)
                        if (lt.indexOf(tgt) < 0) lt.push(tgt)
                        w.loadedBoundTps = lt
                        synced = true
                        break
                    }
                }
            }
            if (!synced && root._loadedPages) {
                const np = root._loadedPages.slice()
                for (let i = 0; i < np.length; ++i) {
                    const items = np[i] && np[i].items
                    if (!items || typeof items.length !== "number") continue
                    for (let j = 0; j < items.length; ++j) {
                        if (items[j] && items[j].id === oid) {
                            const ltRaw = (items[j].loadedBoundTps && typeof items[j].loadedBoundTps.length === "number") ? items[j].loadedBoundTps : []
                            const lt = asNativeArray(ltRaw)
                            if (lt.indexOf(tgt) < 0) lt.push(tgt)
                            items[j] = Object.assign({}, items[j], { loadedBoundTps: lt })
                            np[i] = Object.assign({}, np[i], { items: items })
                            root._loadedPages = np
                            synced = true
                            break
                        }
                    }
                    if (synced) break
                }
            }
        }
        return true
    }
    // 解除某 targetProperty 的绑定。
    function unbindTagFromSelectedObject(targetProperty) {
        return root.unbindTagFromWidget(root.bindingEditorTarget, targetProperty)
    }
    function unbindTagFromWidget(identity, targetProperty) {
        const target = root.checkedBindingIdentity(identity)
        const item = target ? target.item : null
        if (!item || !targetProperty) {
            root.showStatus("解绑失败：所选图元或目标属性无效")
            return false
        }
        const prev = root.bindingOverlayForItem(item)
        if (!prev.some(function(b) { return b && b.targetProperty === targetProperty })) {
            root.showStatus("解绑失败：目标不是当前实例的用户绑定")
            return false
        }
        const filtered = prev.filter(b => !(b && b.targetProperty === targetProperty))
        const all = Object.assign({}, root.objectBindings)
        all[target.widgetId] = filtered
        root.objectBindings = all
        root.bindingEditRevision += 1
        root.projectDirty = true   // #1177 P0-B Task1：bindings 解除绑定产生未保存修改
        root.syncWidgetBindingsToCanvas(target.widgetId)
        return true
    }
    // #1177 展示闭环：右侧检查器编辑（文字/几何/颜色/属性）→ 写回画布当前选中实例，立即重绘并标记未保存。
    property int inspectorRevision: 0
    // 当前选中（canvas 画布）的图元快照，供右栏真实检查器绑定显示；选中或编辑后刷新。
    property var activeInspectorWidget: null
    function refreshInspectorWidget() {
        const c = root.inspectorCanvas()
        root.activeInspectorWidget = c ? c.selectedWidget : null
    }
    function inspectorCanvas() {
        const it = pageHost.item
        return (root.canvasActive && it && ("updateWidgetPos" in it)) ? it : null
    }
    // #1177 组态编辑：检查器一律写 Controller 的当前编辑文档权威（按稳定 objectId），
    // 画布由 editingDocumentChanged 信号刷新投影，不再把 QML 本地数组当工程事实源。
    function applyInspectorEdit(field, value) {
        const c = root.inspectorCanvas()
        if (!c) return
        const i = c.selectedWidgetIndex
        if (typeof i !== "number" || i < 0) return
        const w = c.selectedWidget
        const ctrl = projectDocumentController
        if (!w || !ctrl) return
        const modern = ModernPresentation.identity(w.type || w.componentType, w.assetId)
        const modernError = root.modernDesignValueError(modern, field, value)
        if (modernError) { root.showStatus(modernError); return }
        if (field === "__appearance" && (modern || (value && ModernPresentation.identity(value.type, value.assetId)))) {
            root.showStatus("新工业表现图元须从资产库独立添加，尚不支持旧图元迁移")
            return
        }
        const oid = String(w.id || "")
        if (oid.length === 0) return
        // 先把画布本地增删/拖拽结果同步进权威，避免属性编辑覆盖尚未提交的几何变更。
        if (ctrl.hasEditingSession && typeof c.syncCanvasToController === "function")
            c.syncCanvasToController()
        if (!ctrl.hasEditingSession) {
            // 新建工程/无会话兜底：保持既有画布本地编辑，不让检查器失效。
            if (field === "label") c.renameSelectedWidget(String(value))
            else if (field === "x") c.updateWidgetPos(i, Number(value), c.selectedWidget.y)
            else if (field === "y") c.updateWidgetPos(i, c.selectedWidget.x, Number(value))
            else if (field === "w") c.resizeWidget(i, Number(value), c.selectedWidget.h)
            else if (field === "h") c.resizeWidget(i, c.selectedWidget.w, Number(value))
            else if (field === "color") c.setWidgetColor(i, value)
            else if (field === "__appearance") c.updateWidgetProperties(i, {
                type: String(value.type || ""),
                assetId: String(value.assetId || ""),
                componentType: String(value.type || ""),
                sourceVersion: String(value.version || ""),
                designerEntryUri: String(value.designerEntryUri || ""),
                runtimeEntryUri: String(value.runtimeEntryUri || ""),
                fromAssetCatalog: true
            })
            else {
                const localPatch = ({})
                localPatch[field] = value
                c.updateWidgetProperties(i, localPatch)
            }
            root.inspectorRevision += 1
            return
        }
        const patch = ({})
        const grid = (typeof c.canvasGridSize === "number" && c.canvasGridSize > 0) ? c.canvasGridSize : 1
        if (field === "label") patch.label = String(value)
        else if (field === "x") patch.x = Math.round(Number(value) / grid) * grid
        else if (field === "y") patch.y = Math.round(Number(value) / grid) * grid
        else if (field === "w") patch.width = Number(value)
        else if (field === "h") patch.height = Number(value)
        else if (field === "color") patch.color = String(value)
        else if (field === "__appearance") {
            patch.type = String(value.type || "")
            patch.assetId = String(value.assetId || "")
            patch.componentType = String(value.type || "")
            patch.sourceVersion = String(value.version || "")
            patch.designerEntryUri = String(value.designerEntryUri || "")
            patch.runtimeEntryUri = String(value.runtimeEntryUri || "")
            patch.fromAssetCatalog = true
        } else {
            // 组件自身属性（标题/单位/实时值/数据质量等）落在 canonical item.properties。
            const props = ({})
            const cur = w.componentProperties || ({})
            for (const k in cur) props[k] = cur[k]
            props[field] = value
            patch.properties = props
        }
        if (ctrl.updateEditingItem(oid, patch)) {
            root.projectDirty = true
            root.inspectorRevision += 1
        }
    }
    // 对象投影外观：从权威资产目录列出可选工业图元，用户显式选择，
    // 不按对象名隐式猜测。选择结果写进工程项顶层字段（不是 properties 子对象）。
    function objectAppearanceOptions() {
        if (!projectDocumentController || !projectDocumentController.assetCatalog) return []
        const comps = root.asNativeArray(projectDocumentController.assetCatalog().components || [])
        const out = []
        for (let i = 0; i < comps.length; ++i) {
            const c = comps[i] || {}
            const t = String(c.type || "")
            // New read-only forms are independent assets, not an existing object appearance migration.
            if (t.length === 0 || ModernPresentation.identity(t, c.id)) continue
            out.push({
                type: t,
                label: String(c.name || c.id || t),
                assetId: String(c.id || ""),
                version: String(c.version || ""),
                designerEntryUri: String(c.designerEntryUri || ""),
                runtimeEntryUri: String(c.runtimeEntryUri || "")
            })
        }
        return out
    }

    // 把对象投影图元切换到用户选中的权威资产外观，保留 objectRef/memberRefs 与工程身份。
    function applyObjectAppearance(asset) {
        if (!asset || !asset.type) return false
        const c = root.inspectorCanvas()
        const w = c ? c.selectedWidget : null
        if (!w || !w.objectRef) return false
        return root.applyInspectorEdit("__appearance", asset)
    }

    // 组件属性编辑 schema：来自 C++ catalog（中文名/类型/默认值/单位），驱动检查器动态生成控件。
    function componentPropertySchema(type) {
        if (!projectDocumentController || !type
                || typeof projectDocumentController.componentSchemaFor !== "function") return []
        const s = projectDocumentController.componentSchemaFor(String(type))
        return root.asNativeArray((s && s.properties) ? s.properties : [])
    }
    function instancePropertyDecision(w) {
        if (!w || !projectDocumentController) return {state:"blocked", properties:[]}
        const ctrl = projectDocumentController
        const a = (ctrl.assetCatalog && ctrl.assetCatalog()) || {}
        const u = (ctrl.userComponentCatalog && ctrl.userComponentCatalog()) || {}
        return Catalogs.instanceMetadataDecision(w, a.components, u.components)
    }
    function instancePropertySchema(w) {
        const d = root.instancePropertyDecision(w)
        if (d.state === "verified") return d.properties
        if (d.state === "blocked") return []
        return root.componentPropertySchema(w.type)
    }
    function inspectorPropertyRows(w) {
        return Catalogs.uniquePropertyRows(root.instancePropertySchema(w))
    }
    function propertyReadingName(desc) { return Catalogs.propertyReadingName(desc) }
    function bindingTargetTypeReadingName() {
        const target = root.bindingEditorTarget
        if (!target || !target.item) return ""
        const w = target.item
        const ctrl = projectDocumentController
        const installed = ctrl && ctrl.assetCatalog ? root.asNativeArray((ctrl.assetCatalog() || {}).components) : []
        const matches = installed.filter(function(c) { return c.id === w.assetId && (!w.sourceVersion || c.version === w.sourceVersion) })
        if (matches.length === 1 && matches[0].name) return String(matches[0].name)
        const type = String(w.componentType || w.type || "")
        const schema = ctrl && type && ctrl.componentSchemaFor ? ctrl.componentSchemaFor(type) : {}
        return String((schema || {}).title || type)
    }
    function bindingPropertyReadingName(propertyId) {
        const target = root.bindingEditorTarget
        if (target) {
            const item = target.item || {}
            const row = root.inspectorPropertyRows(item).find(function(d) { return d.id === propertyId })
            if (row) return root.propertyReadingName(row)
        }
        return root.propertyReadingName({id: propertyId, name: propertyId})
    }
    // Exact persisted fallback vocabulary; empty string is the existing clear
    // sentinel, not a new Runtime value. Zero and false are real configured data.
    function fallbackReading(raw) {
        if (raw === undefined || raw === null) return "未配置"
        if (raw === "") return "已清空（无回退）"
        if (typeof raw === "boolean") return String(raw) + "（布尔）"
        if (typeof raw === "number") return String(raw) + "（数值）"
        return JSON.stringify(raw) + "（文本）"
    }
    // Authoritative read-only source projection. Do not consume the preview
    // BindingModel array, which deduplicates target properties and omits enabled.
    function bindingReadSources(target, propertyId) {
        const tags = root.projectTagNames()
        const rows = root.bindingRowsForInstance(target.item).filter(function(b) {
            return !propertyId || b.propertyName === propertyId
        }).map(function(b) { return Object.assign({}, b, {missing: !b.tag || tags.indexOf(b.tag) < 0}) })
        const ctrl = projectDocumentController
        const conns = ctrl && ctrl.hasEditingSession ? ctrl.editingMeasurementConnections() || [] : []
        const objects = ctrl && ctrl.hasEditingSession ? ctrl.editingObjectInstances() || [] : []
        const types = ctrl && ctrl.hasEditingSession ? ctrl.editingObjectTypes() || [] : []
        const members = root.asNativeArray(root.memberPresentationRefs).filter(function(r) {
            return r.projectId === target.projectId && r.pageId === target.pageId && r.widgetId === target.widgetId
                && (!propertyId || r.targetProperty === propertyId)
        }).map(function(m) {
            const conn = conns.find(function(c) { return c.id === m.connectionId })
            const obj = objects.find(function(o) { return o.id === m.objectInstanceId })
            const type = obj && types.find(function(t) { return obj.typeRef && t.id === obj.typeRef.id && t.version === obj.typeRef.version })
            const md = type && (type.members || []).find(function(d) { return d.id === m.memberId })
            const point = root.projectTags.find(function(t) { return t && (String(t.id || "") === m.pointId
                || String(t.name || "") === m.pointId) })
            return Object.assign({}, m, {objectName: obj ? obj.name : "对象未解析", memberName: md ? md.name : "成员未解析",
                pointName: point ? point.name : "", unresolved: !conn || !obj || !md || !point
                    || String(conn.resolution || "").toLowerCase() === "unresolved"})
        })
        const activeRows = rows.filter(function(r) { return r.enabled !== false })
        const activeMembers = members.filter(function(r) { return r.status === "draft" })
        const counts = new Map()
        for (const row of activeRows) counts.set(row.propertyName, (counts.get(row.propertyName) || 0) + 1)
        for (const member of activeMembers) counts.set(member.targetProperty, (counts.get(member.targetProperty) || 0) + 1)
        return {rows:rows, members:members, activeRows:activeRows, activeMembers:activeMembers,
            inactiveRows:rows.filter(function(r) { return r.enabled === false }),
            disabledMembers:members.filter(function(r) { return r.status === "disabled" }),
            unknownMembers:members.filter(function(r) { return r.status !== "draft" && r.status !== "disabled" }),
            conflict:Array.from(counts.values()).some(function(n) { return n > 1 })}
    }
    function canvasBindingReading(widgetId, pageId) {
        const target = root.bindingIdentityForWidget(widgetId)
        if (!target || target.pageId !== pageId) return "图元来源未确定"
        const sources = root.bindingReadSources(target)
        const parts = []
        const rows = sources.activeRows
        const members = sources.activeMembers
        if (rows.length) {
            const missing = rows.filter(function(r) { return r.missing })
            const first = String(rows[0].tag || "未指定")
            parts.push("点位绑定 " + rows.length + " 项 · " + first + (missing.length ? " · 缺失 " + missing.length + " 项" : ""))
        }
        if (members.length) {
            const unresolved = members.filter(function(m) { return m.unresolved })
            parts.push("成员引用 " + members.length + " 项" + (unresolved.length ? " · 未解析 " + unresolved.length + " 项" : " · 设计期"))
        }
        if (sources.inactiveRows.length) {
            const missing = sources.inactiveRows.filter(function(r) { return r.missing })
            parts.push("已禁用点位 " + sources.inactiveRows.length + " 项" + (missing.length ? " · 缺失 " + missing.length + " 项" : ""))
        }
        if (sources.disabledMembers.length) parts.push("成员引用已禁用 " + sources.disabledMembers.length + " 项")
        if (sources.unknownMembers.length) parts.push("成员引用状态未知 " + sources.unknownMembers.length + " 项")
        if (sources.conflict) parts.push("来源冲突")
        return parts.length ? parts.join("；") : "未绑定点位或成员"
    }
    function inspectorPropertySource(w, propertyId) {
        const target = root.bindingEditorTarget
        if (!target || !w || target.widgetId !== String(w.id || ""))
            return {source:"未确定目标", fallback:"—", observation:"—（未接入现场）"}
        const sources = root.bindingReadSources(target, propertyId)
        const activeRows = sources.activeRows
        const activeMembers = sources.activeMembers
        const parts = []
        let fallback = "不适用"
        if (sources.conflict) {
            parts.push("来源冲突 · 请核查绑定")
            fallback = "冲突 · 未确定"
        } else if (activeRows.length === 1) {
            const row = activeRows[0]
            parts.push((row.missing ? "点位缺失：" : "点位：") + (row.tag || "未指定") + " · 路径 " + (row.sourcePath || "value"))
            fallback = root.fallbackReading(row.fallbackRaw)
        } else if (activeMembers.length === 1) {
            const member = activeMembers[0]
            parts.push("成员：" + member.objectName + " / " + member.memberName
                + (member.pointName ? " · 点位 " + member.pointName : " · 点位未解析")
                + (member.unresolved ? " · 未解析" : " · 设计期引用"))
            fallback = "不适用（成员引用）"
        }
        if (sources.inactiveRows.length) {
            parts.push("已禁用点位：" + sources.inactiveRows.map(function(row) {
                return (row.tag || "未指定") + " · 路径 " + (row.sourcePath || "value") + (row.missing ? " · 缺失" : "")
            }).join("、"))
            if (!activeRows.length && !activeMembers.length)
                fallback = "已禁用 · " + (sources.inactiveRows.length === 1 ? root.fallbackReading(sources.inactiveRows[0].fallbackRaw) : "多个配置")
        }
        if (sources.disabledMembers.length) parts.push("成员引用已禁用")
        if (sources.unknownMembers.length) parts.push("成员引用状态未知")
        return {source:parts.length ? parts.join("；") : "未绑定（设计配置）", fallback:fallback,
            observation:"—（未接入现场）", hasSource:sources.rows.length > 0 || sources.members.length > 0}
    }
    // This is the design-property writer, distinct from the widget's title,
    // geometry and appearance commands. In particular properties.label must
    // not rename the widget or update any binding/fallback.
    function modernDesignValueError(modern, field, value) {
        if (!modern) return ""
        if (field === "appearancePalette" && !ModernPresentation.palette(value)) return "工程表现配色无效，工程未修改"
        if ((modern.type === "IndustrialStateBadge" && field === "state" || modern.type === "IndustrialMetricReadout" && field === "status")
                && !ModernPresentation.stateChoices().some(choice => choice.value === value)) return "请选择有效的设计状态，工程未修改"
        if (modern.type === "IndustrialStateBadge" && field === "showLabel" && typeof value !== "boolean") return "显示标签需要明确的是/否，工程未修改"
        return ""
    }
    function applyComponentDesignValue(identityKey, propertyId, value) {
        const current = root.bindingEditorTarget
        const canvas = root.inspectorCanvas()
        if (!root.canvasActive || !current || current.key !== identityKey
                || !canvas || !canvas.selectedWidget || canvas.selectedWidget.id !== current.widgetId) {
            root.showStatus("图元已切换，未写入旧属性")
            return false
        }
        const desc = root.inspectorPropertyRows(canvas.selectedWidget).find(function(d) { return d.id === propertyId })
        if (!desc || desc.conflict || (!desc.editable && !desc.bindable)) return false
        const modern = ModernPresentation.identity(canvas.selectedWidget.type || canvas.selectedWidget.componentType, canvas.selectedWidget.assetId)
        const modernError = root.modernDesignValueError(modern, propertyId, value)
        if (modernError) { root.showStatus(modernError); return false }
        const ctrl = projectDocumentController
        if (!ctrl || !ctrl.hasEditingSession) return false
        if (typeof canvas.syncCanvasToController === "function") canvas.syncCanvasToController()
        if (!root.bindingEditorTarget || root.bindingEditorTarget.key !== identityKey) return false
        const item = ctrl.editingItem(current.widgetId)
        if (!item || !item.id) return false
        const properties = Object.assign({}, item.properties || {})
        if (Object.prototype.hasOwnProperty.call(properties, propertyId) && properties[propertyId] === value)
            return true
        properties[propertyId] = value
        if (!ctrl.updateEditingItem(current.widgetId, {properties: properties})) return false
        root.projectDirty = true
        root.inspectorRevision += 1
        return true
    }
    function componentPropertyValue(w, id, defaultValue) {
        if (w && w.componentProperties && w.componentProperties[id] !== undefined)
            return w.componentProperties[id]
        return (defaultValue !== undefined) ? defaultValue : ""
    }
    // #1177 契约 4：按 catalog schema 显式校验输入。返回 {ok, value, message}。
    // 空串/NaN/非法布尔/整数位小数一律拒绝，绝不把 0/NaN/false 静默写进工程权威。
    function validatePropertyInput(desc, text) {
        const vt = String((desc && desc.valueType) ? desc.valueType : "string").toLowerCase()
        const raw = String(text === undefined || text === null ? "" : text)
        if (vt === "double" || vt === "int" || vt === "int64" || vt === "number" || vt === "float") {
            const t = raw.trim()
            if (t.length === 0) return { ok: false, value: 0, message: "数值不能为空" }
            const n = Number(t)
            if (!isFinite(n)) return { ok: false, value: 0, message: "不是有效数值" }
            if ((vt === "int" || vt === "int64") && !Number.isSafeInteger(n))
                return { ok: false, value: 0, message: "需要可精确表示的整数" }
            return { ok: true, value: n, message: "" }
        }
        if (vt === "bool" || vt === "boolean") {
            const t = raw.trim().toLowerCase()
            if (t === "true" || t === "1") return { ok: true, value: true, message: "" }
            if (t === "false" || t === "0") return { ok: true, value: false, message: "" }
            return { ok: false, value: false, message: "仅接受 true/false/1/0" }
        }
        return { ok: true, value: raw, message: "" }
    }
    function inspectorWidget() {
        root.inspectorRevision
        const c = root.inspectorCanvas()
        if (!c || !c.selectedWidget) return null
        return c.selectedWidget
    }
    // 取证/测试辅助：按 id 在 canvas 画布真实选中图元（等同鼠标点选，触发选中→检查器刷新）。
    function selectWidgetById(id) {
        const c = root.inspectorCanvas()
        if (!c) return false
        const ws = c.canvasWidgets
        for (let i = 0; i < ws.length; ++i) {
            if (ws[i] && ws[i].id === id) {
                c.setWidgetSelection([id], false)
                return true
            }
        }
        return false
    }
    // 按 objectId 汇总当前用户 Binding，供检查器 Binding 页显示（不另立数据源）。
    function inspectorBindings() {
        root.inspectorRevision
        const oid = root.selectedObjectId
        const raw = (root.objectBindings && oid) ? root.objectBindings[oid] : undefined
        if (raw === undefined) return []
        const arr = root.asNativeArray(raw)
        return arr.map(function (b) {
            return { tp: (b && b.targetProperty) ? String(b.targetProperty) : "",
                     ref: (b && b.sourceRef) ? String(b.sourceRef) : "" }
        })
    }
    Connections {
        target: root
        function onSelectedObjectIdChanged() { root.refreshInspectorWidget() }
        function onInspectorRevisionChanged() { root.refreshInspectorWidget() }
    }

    // 模板中心入口；从模板创建独立工程，不是打开运行示例。
    function openTemplateCenter() {
        root.activatePage("projectNew")
    }
    // CLI 与兼容信号保留的历史函数名，语义已改为进入工程模板中心。
    function openBundledSample() {
        root.openTemplateCenter()
    }
    // projectNew 的模板源：由 main.cpp 逐级定位的真实只读工程模板。
    // 不凭空造模板；没有随程序安装的模板时列表为空，模板中心显示明确不可用状态。
    readonly property var newProjectTemplates: (function () {
        const paths = (typeof bundledTemplatePaths !== "undefined") ? bundledTemplatePaths : []
        const labels = (typeof bundledTemplateLabels !== "undefined") ? bundledTemplateLabels : []
        // 首次使用按稳定模板身份呈现真实内容；缺失某个安装模板时其余条目身份不变。
        const details = {
            "pump-station-monitoring-canonical": {
                label: "泵站监控｜画面编辑示例",
                description: "已有泵站画面与3个数据点，适合学习组态。未连接现场数据。"
            },
            "tank-level-monitoring-canonical": {
                label: "储罐液位监控｜非泵画面示例",
                description: "液位、温度与溢流状态的监测画面。未连接现场数据。"
            },
            "dual-pump-monitoring-canonical": {
                label: "双泵站监控｜模型配置示例",
                description: "同型两台泵、应用角色与独立成员连接，待配置数据来源。"
            }
        }
        const out = []
        for (let i = 0; i < paths.length; ++i) {
            const source = String(paths[i] || "")
            const fileName = source.split(/[\\/]/).pop().replace(/\.hy$/i, "")
            const detail = details[fileName] || ({})
            out.push({
                key: "template-" + (fileName || String(i)),
                label: detail.label || ((i < labels.length) ? labels[i] : ("工程模板 " + (i + 1))),
                description: detail.description
                    || "从随程序提供的工程模板创建独立用户工程；模板原件不会被改写。",
                source: source
            })
        }
        return out
    })()
    // 模板创建是真实工程动作：复制为用户副本 → 经同一 open/会话权威载入 → 进入画面编辑器。
    // 任何一步失败都给明确错误，绝不静默跳回或伪装成功。
    // 模板创建会调用 controller.createProjectFromTemplate → createProject，后者清空
    // 当前会话的工业模型 baseline/dirty。必须先获得本次保存/放弃/取消确认，
    // 取消不得创建半成品工程或破坏旧会话。
    function createFromTemplate(key, name) {
        if (root.currentProject && root.currentProject.projectId && root.projectDirty) {
            root._pendingTemplateKey = String(key || "")
            root._pendingTemplateName = (name && String(name).trim()) ? String(name).trim() : ""
            root.openConfirm = {
                active: true, action: "template", filePath: root._pendingTemplateKey,
                label: root._pendingTemplateName || "模板工程",
                needConfirm: true, restoreContext: false
            }
            return false
        }
        return root._doCreateFromTemplate(key, name)
    }
    function _doCreateFromTemplate(key, name) {
        let src = ""
        const tpls = root.newProjectTemplates
        for (let i = 0; i < tpls.length; ++i)
            if (tpls[i].key === key) src = tpls[i].source
        if (!src || String(src).length === 0) {
            root.showStatus("模板不可用：未找到随程序提供的工程模板"); return false
        }
        if (!projectDocumentController
                || typeof projectDocumentController.createProjectFromTemplate !== "function") {
            root.showStatus("模板创建不可用：当前版本不支持铸造独立工程实例"); return false
        }
        // 真实模板实例化：C++ 权威铸造新身份 + 新可写路径 + 克隆 content，模板原件不变。
        // 连续两次必然得到不同工程身份与文件，绝不复用固定用户副本。
        const proposed = (name && String(name).trim() && String(name).trim() !== "未命名工程")
            ? String(name).trim() : ""
        const made = projectDocumentController.createProjectFromTemplate(
            String(src), proposed || "模板工程", "designer")
        if (!made || !made.projectId || !made.path) {
            root.showStatus("模板创建失败：" + ((projectDocumentController && projectDocumentController.lastError)
                || "无法铸造独立工程实例")); return false
        }
        // 新建实例以普通打开语义载入（不恢复上次上下文），落到工程概览。
        return root.openProjectAt(String(made.path))
    }

    // Binding validity comes only from the active project's tag definitions.
    // #1177 新建点位：唯一权威是 Controller 编辑文档的 canonical `content.data.tags`。
    // projectTags 只是只读投影：新增必须经 addEditingTag 写入权威，再从权威刷新，
    // 保存补丁不得反向整表回写本投影，避免缓存分叉静默覆盖工程事实。
    property var projectTags: []
    function syncProjectTagsFromAuthority() {
        const ctrl = projectDocumentController
        const doc = (ctrl && ctrl.hasEditingSession) ? ctrl.editingDocument : null
        const project = (doc && doc.project) ? doc.project : ({})
        const raw = project.tags
        const out = []
        if (raw && typeof raw.length === "number") {
            for (let i = 0; i < raw.length; ++i) out.push(raw[i])
        }
        root.projectTags = out
    }
    function projectTagNames() {
        const out = []
        for (let i = 0; i < root.projectTags.length; ++i) {
            const t = root.projectTags[i]
            if (t && t.name) out.push(String(t.name))
        }
        return out
    }
    // tags 只发意图（createPointRequested），此处执行工程事实变更。
    function addProjectTag(def) {
        if (!root.projectReady || !root.currentProject.projectId) {
            root.showStatus("请先新建或打开工程，再定义点位")
            return false
        }
        if (!def || !def.name) {
            root.showStatus("点位名称不能为空")
            return false
        }
        const name = String(def.name).trim()
        if (name.length === 0) {
            root.showStatus("点位名称不能为空")
            return false
        }
        if (["double", "int", "bool", "string"].indexOf(String(def.dataType || "")) < 0) {
            root.showStatus("不支持的点位数据类型")
            return false
        }
        // 走工程权威：由 Controller 生成稳定 canonical id，不再由 QML 造无身份的点位。
        const ctrl = projectDocumentController
        if (!ctrl || typeof ctrl.addEditingTagDraft !== "function") {
            root.showStatus("当前工程不支持点位定义（权威接口不可用）")
            return false
        }
        const created = ctrl.addEditingTagDraft(
            name, String(def.dataType), String(def.unit || ""),
            String(def.description || ""), ctrl.editingRevision)
        if (!created || !created.id) {
            root.showStatus("点位新增失败：" + (ctrl.lastError || "未知原因"))
            return false
        }
        root.syncProjectTagsFromAuthority()
        root.projectDirty = true
        root.refreshProjectStructure()
        root.showStatus("已新增点位定义：" + name + "（请保存工程）")
        return true
    }
    property var validationErrors: []
    property var validationWarnings: []
    property var validationInfos: []
    // 区分「尚未运行校验」与「校验通过」，避免默认显示假成功。
    property bool validationRan: false
    // 验证结果只属于运行它的那份工程事实：validationFactKey 记录当时的权威修订+工程身份。
    // 任何工程事实变更（画面/点位/数据源/Binding/对象属性）推进 editingRevision 或改身份后，
    // 结果自动变为「已过期」，引导用户重新验证；保存不推进修订，故保存不会伪造新的验证。
    property string validationFactKey: ""
    property string validationTime: ""
    readonly property bool validationStale: root.validationRan
        && root.validationFactKey !== root.currentValidationFactKey()
    function currentValidationFactKey() {
        const pid = (root.currentProject && root.currentProject.projectId)
            ? String(root.currentProject.projectId) : ""
        const rev = (typeof projectDocumentController !== "undefined"
            && projectDocumentController && projectDocumentController.hasEditingSession)
            ? Number(projectDocumentController.editingRevision) : -1
        // dirty 纳入基准：未保存的 QML 侧编辑（点位/Binding/主题等）也能立即使结果过期；
        // 保存会推进 rev，故保存后 key 仍与验证时不同——保存不等于重新验证。
        return pid + "@" + rev + "@" + root.bindingEditRevision
            + "@" + (root.projectDirty ? "dirty" : "clean")
    }
    // 打开新工程/新建工程：不得继承上一工程的验证成功状态或时间。
    function resetValidationState() {
        root.validationRan = false
        root.validationFactKey = ""
        root.validationTime = ""
        root.validationErrors = []
        root.validationWarnings = []
        root.validationInfos = []
    }
    // #1177：构造「只读」的当前编辑工程投影供真实校验使用（与保存同源，但不落盘、
    // 不改缓存、不触发 commitProject 的质量门与状态写回）。
    function buildValidationDocument() {
        const cur = root.currentProject || {}
        const ctrl = projectDocumentController
        const editing = ctrl && ctrl.hasEditingSession ? ctrl.editingDocument : null
        const same = editing && editing.project
            && String(editing.project.projectId || "") === String(cur.projectId || "")
        if (!root.projectReady || !same) return null
        const src = editing
        const project = src.project
        const entryPageId = String(project.entryPageId || "")
        // Reject an unscoped overlay if its identity became ambiguous after
        // an earlier edit. Never silently apply it to either page.
        if (root.ambiguousBindingOverlayId(project.pages)) return null
        const counts = root.bindingIdentityCounts(project.pages)
        // Validate current engineering facts, including unsaved bindings binding intent.
        const pages = root.asNativeArray(project.pages).map(function (pg) {
            const items = root.asNativeArray(pg.items).map(function (it) {
                return Object.assign({}, it, root.bindingFieldsForProjection(it, root.objectBindings, counts))
            })
            return Object.assign({}, pg, { items: items })
        })
        return {
            // Pass through the authority-owned model slots for validation;
            // do not synthesize another object/definition state in QML.
            canonicalContent: src && src.canonicalContent ? src.canonicalContent : ({}),
            project: {
                projectId: cur.projectId || "",
                name: cur.name || "",
                entryPageId: entryPageId,
                pages: pages,
                tags: root.asNativeArray(project.tags),
                // 采集端点引用保护：校验器必须看到权威数据源投影，否则已配置的
                // MQTT 来源会被误判为无效。只读取，不在 QML 另建数据源副本。
                dataSources: project.dataSources || []
            }
        }
    }

    // 校验问题文本只使用用户可理解的图元/对象显示名；定位仍绑定稳定 objectId。
    // 依次查画布实例快照、跨页页面缓存，再查工程对象/点位/画面，均查不到时用通用称谓，
    // 绝不把 w1 / obj-… 这类内部标识直接暴露给用户。
    function validationObjectLabel(oid) {
        const key = String(oid || "")
        const widgets = root.lastCanvasWidgets || []
        for (let i = 0; i < widgets.length; ++i) {
            const w = widgets[i] || {}
            if (String(w.id || "") === key)
                return String(w.displayLabel || w.label || w.title || "")
        }
        const pages = root._loadedPages || []
        for (let p = 0; p < pages.length; ++p) {
            const items = (pages[p] && pages[p].items) || []
            for (let j = 0; j < items.length; ++j) {
                const it = items[j] || {}
                if (String(it.id || "") === key)
                    return String(it.displayLabel || it.label || it.title || "")
            }
        }
        const kinds = ["industrialObjectType", "industrialObject", "industrialAppDefinition",
                       "industrialApp", "dataSource", "point", "screen"]
        for (let k = 0; k < kinds.length; ++k) {
            const shown = root.objectDisplayName(kinds[k], key)
            if (shown && shown !== key) return shown
        }
        return ""
    }
    // 扫描跨页绑定，找出引用了已不存在数据源（tag 不在 tagCatalog）的悬空绑定；
    // 同时调用 C++ 真实分级校验（页面/图元结构、点位定义、入口页），合并呈现。
    function runValidation() {
        // Validate the same authoritative pages and binding projection used
        // for saving, not detached overlay entries belonging to deleted items.
        const document = root.buildValidationDocument()
        const ctrl = projectDocumentController
        const result = document && ctrl && typeof ctrl.validateDesignerDocument === "function"
            ? ctrl.validateDesignerDocument(document) : null
        if (!result || result.errors === undefined || result.warnings === undefined || result.infos === undefined) {
            root.resetValidationState()
            root.validationErrors = [{ level: "error", message: root.ambiguousBindingOverlayId()
                ? "无法校验：跨画面重复图元身份存在未定位的绑定编辑，隔离预览已拒绝。"
                : "无法校验：当前工程或校验服务不可用。",
                sourceFb: "", objectId: "", targetPageId: "validation" }]
            root.showStatus("校验失败：当前工程或校验服务不可用")
            return root.validationErrors
        }
        const allErrors = root.asNativeArray(result.errors)
        const structWarnings = root.asNativeArray(result.warnings)
        const structInfos = root.asNativeArray(result.infos)
        root.validationErrors = allErrors
        root.validationWarnings = structWarnings
        root.validationInfos = allErrors.length === 0 ? structInfos : []
        root.validationFactKey = root.currentValidationFactKey()
        root.validationTime = new Date().toISOString()
        root.validationRan = true
        return allErrors
    }
    // 从问题行按领域意图回到对象：带画面身份的问题直接进入所属画面并选中对象；
    // 仅有对象身份的历史问题保留原目标路由语义（如绑定编辑器）。
    function canLocateIssue(issue) {
        if (!issue || !root.projectReady || (root.validationRan && root.validationStale)) return false
        const ctrl = projectDocumentController
        if (!ctrl || !ctrl.hasEditingSession) return false
        if (issue.targetKind === "connection") {
            const id = String(issue.targetId || ""), parent = String(issue.targetParentId || "")
            if (!id || !parent || typeof ctrl.editingMeasurementConnections !== "function") return false
            const rows = root.asNativeArray(ctrl.editingMeasurementConnections())
                .filter(function(c) { return String(c.id || "") === id })
            return rows.length === 1 && String((rows[0].target || {}).objectInstanceId || "") === parent
        }
        if (issue.targetKind === "point") {
            const id = String(issue.targetId || "")
            return !!id && root.asNativeArray((ctrl.editingDocument.project || {}).tags)
                .filter(function(t) { return String(t.id || "") === id }).length === 1
        }
        if (issue.pageId && issue.objectId) {
            const pages = root.asNativeArray((ctrl.editingDocument.project || {}).pages)
                .filter(function(p) { return String(p.id || "") === String(issue.pageId) })
            return pages.length === 1 && root.asNativeArray(pages[0].items)
                .filter(function(item) { return String(item.id || "") === String(issue.objectId) }).length === 1
        }
        return false
    }
    function issueLocationLabel(issue) {
        if (!root.canLocateIssue(issue)) return ""
        return issue.targetKind === "connection" ? "定位到成员连接"
            : (issue.targetKind === "point" ? "定位到工程点位" : "定位到画面图元")
    }
    function jumpToIssue(issue) {
        if (!root.canLocateIssue(issue)) {
            root.showStatus("该问题无唯一可定位对象，或校验结果已过期；请重新校验或按提示修复。")
            return false
        }
        return root.navigateTo("validation.issue", issue)
    }
    // C03/C04：用户在校验面板对双来源冲突显式选择保留点位或成员引用。
    // 目标身份来自问题行，来源 id 从唯一编辑权威读取，事务由 Controller 一次提交；
    // 用户所见诊断必须仍对应当前工程事实，过期即要求重新校验，不自动重试该操作。
    function resolveBindingSourceConflict(issue, mode) {
        if (!issue || (mode !== "keepTag" && mode !== "keepMember")) return false
        const ctrl = projectDocumentController
        if (!ctrl || typeof ctrl.resolveEditingBindingSourceConflict !== "function") return false
        // 过期诊断防护：点击时校验结果必须属于当前 authoritative 事实（修订/身份/dirty）。
        if (!root.validationRan || root.validationStale
                || root.validationFactKey !== root.currentValidationFactKey()) {
            root.showStatus("诊断已过期，请重新校验后再选择来源")
            root.runValidation()
            return false
        }
        const pageId = String(issue.pageId || "")
        const widgetId = String(issue.objectId || "")
        const property = String(issue.sourceRef || "")
        const doc = ctrl.editingDocument || {}
        const pages = ((doc.project || {}).pages) || []
        let bindingId = "", refId = ""
        for (let i = 0; i < pages.length; ++i) {
            const pg = pages[i]
            if (!pg || pg.id !== pageId) continue
            const items = pg.items || []
            for (let j = 0; j < items.length; ++j) {
                const it = items[j]
                if (!it || it.id !== widgetId) continue
                const models = (it.bindingModels || []).filter(function (m) {
                    return m && m.targetProperty === property
                })
                const refs = (it.memberPresentationRefs || []).filter(function (r) {
                    return r && r.targetProperty === property
                })
                if (models.length === 1 && refs.length === 1) {
                    bindingId = String(models[0].id || "")
                    refId = String(refs[0].id || "")
                }
            }
        }
        if (!bindingId || !refId) {
            root.showStatus("冲突来源已变化，请重新校验后再选择")
            root.runValidation()
            return false
        }
        // R1 保守收口：冲突裁决只允许在"目标无未保存编辑覆盖且权威状态可证明"时进行。
        // 不拿 JSON.stringify 当严格类型/值证明，重复、非法、显式解绑或曾在载入覆盖集合
        // 中的目标都拒绝，以数据保全优先，不替用户猜测。
        const ob = root.objectBindings || {}
        const hasOverlayKey = Object.prototype.hasOwnProperty.call(ob, widgetId)
        const rawOverlay = ob[widgetId]
        if (hasOverlayKey && !Array.isArray(rawOverlay)) {
            root.showStatus("该图元绑定编辑投影形态异常，当前不支持自动裁决，原工程不变")
            return false
        }
        const overlay = hasOverlayKey ? rawOverlay : []
        const authoritativeItem = ctrl.editingItem(widgetId)
        const authoritative = authoritativeItem.bindingModels || []
        const overlayRow = overlay.filter(function (b) {
            return b && String(b.targetProperty || "") === property
        })
        if (overlayRow.length > 1 || (overlayRow.length === 1 && !overlayRow[0].sourceRef)) {
            root.showStatus("该属性存在重复或非法的未保存绑定，当前不支持自动裁决，原工程不变")
            return false
        }
        // 显式空投影（has key 且 []）表示用户主动解除该图元全部绑定；
        // 目标若曾属于载入覆盖集合（loadedBoundTps），当前投影显式存在时不能裁决，
        // 否则 save 时会把显式解绑解释权交给冲突事务而丢失用户决定。
        const loadedTps = authoritativeItem.loadedBoundTps || authoritativeItem._loadedBoundTps || []
        const wasLoadedUserTarget = Array.isArray(loadedTps)
            && loadedTps.some(function (tp) { return String(tp || "") === property })
        const authRowForCheck = authoritative.filter(function (m) {
            return m && String(m.targetProperty || "") === property
        })
        if ((hasOverlayKey && wasLoadedUserTarget)
                || (hasOverlayKey && overlay.length === 0 && authRowForCheck.length > 0)) {
            root.showStatus("该属性有未保存编辑历史，当前不支持自动裁决，原工程不变")
            return false
        }
        // 只要目标有未保存 overlay 行，就无法在 UI 层严格证明与权威逐字段同类型等值；
        // 保守拒绝自动裁决并要求用户自行确认来源，不提示"保存即可解锁"（保存不保证清空 simple）。
        if (overlayRow.length === 1) {
            root.showStatus("该属性有未保存的绑定修改，当前不支持自动裁决，原工程不变")
            return false
        }
        const result = ctrl.resolveEditingBindingSourceConflict(
            pageId, widgetId, property, mode, bindingId, refId, ctrl.editingRevision)
        if (!result || result.ok !== true) {
            const reason = String(ctrl.lastError || "")
            const msg = reason === "BINDING_CONFLICT_SIMPLE_PROJECTION_REQUIRES_SAVE"
                ? "当前版本不支持自动裁决该兼容投影来源冲突，原工程已保留；请由工程师确认来源后手工处理"
                : ("来源选择未生效：" + (reason || "工程已变化，请重新校验"))
            root.showStatus(msg)
            root.runValidation()
            return false
        }
        // R1：keepTag 明确保留普通绑定，故等价的目标 overlay 必须原样保留；
        // 只有 keepMember（正式来源已被事务移除）才清除该目标 overlay。
        // 事务成功后标脏、以新 map 赋值触发通知，其他属性未保存输入原样不动。
        const all = Object.assign({}, root.objectBindings || {})
        let remaining = root.asNativeArray(all[widgetId] || [])
        if (mode === "keepMember")
            remaining = remaining.filter(function (b) {
                return !b || String(b.targetProperty || "") !== property
            })
        if (remaining.length > 0) all[widgetId] = remaining
        else delete all[widgetId]
        root.objectBindings = all
        root.bindingEditRevision += 1
        root.projectDirty = true
        root.showStatus(mode === "keepTag"
            ? "已保留点位绑定，成员引用已移除（尚未保存工程）"
            : "已保留成员引用，点位绑定已移除（尚未保存工程）")
        root.runValidation()
        return true
    }
    // #3073 R3：正式 options.valueType 是类型契约，回退值落盘前必须与之兼容。
    // 未知/缺失 valueType 不施加约束；空串表示用户显式清空，按哨兵值放行。
    function fallbackTypeCompatible(valueType, value) {
        const vt = String(valueType || "").toLowerCase()
        if (vt.length === 0 || value === "") return true
        const numeric = (vt === "double" || vt === "float" || vt === "number" || vt === "real" ||
                         vt === "int" || vt === "integer" || vt === "long" || vt === "short")
        if (numeric) return typeof value === "number"
        if (vt === "bool" || vt === "boolean") return typeof value === "boolean"
        if (vt === "string" || vt === "text") return typeof value === "string"
        return true
    }

    // #3073 R3：资产继承实例解除用户覆盖后，按已批准语义回退到「类型默认」。
    // 类型默认来自 assetCatalog 的正式 component bindingModels，经 materializeComponentInstance
    // 物化（与画布 mapItems 同一事实源），不另造默认值、不新增 Schema 字段。
    function typeDefaultBindingFor(item, tp) {
        if (!projectDocumentController || !item.assetId || item.inherit === false) return null
        const id = String(item.assetId)
        const version = String(item.sourceVersion || "")
        const source = String(item.assetSource || "")
        if (source && source !== "installed" && source !== "project") return null
        const matches = function(catalog) {
            return root.asNativeArray((catalog || {}).components).filter(function(c) {
                return c && String(c.id || "") === id &&
                    (!version || String(c.version || "") === version)
            })
        }
        let installed = [], project = []
        try {
            if (source !== "project") installed = matches(projectDocumentController.assetCatalog())
            if (source !== "installed" && projectDocumentController.userComponentCatalog)
                project = matches(projectDocumentController.userComponentCatalog())
        } catch (e) { return null }
        // Match the canvas origin rule for old versioned project components.
        // An explicit origin never borrows a definition from another catalog.
        // Unversioned historical items may use a unique candidate, never the
        // first arbitrary version or an ambiguous cross-catalog identity.
        const candidates = source === "project" ? project : source === "installed" ? installed
            : version && project.length ? project : project.concat(installed)
        if (candidates.length !== 1) return null
        const comp = candidates[0]
        if (item.componentType && comp.type && String(item.componentType) !== String(comp.type)) return null
        let eff
        try {
            eff = projectDocumentController.materializeComponentInstance(
                comp.defaultProperties || {}, comp.bindingModels || [], {}, []) || {}
        } catch (e) { return null }
        const defaults = root.asNativeArray(eff.bindingModels).filter(function(d) {
            return d && d.targetProperty === tp
        })
        if (defaults.length !== 1 || !defaults[0].sourceRef) return null
        return {
            id: item.id + "-default-binding-" + tp,
            sourceType: "tag", sourceRef: defaults[0].sourceRef,
            sourcePath: "value", targetProperty: tp, enabled: true
        }
    }
    // #1177 ENG-P0：绑定合并（统一在根级，供画布保存与跨页保存共用）。
    // item：画布 widget 或已缓存页面 item（含 bindingModels / loadedBoundTps / id / fromAssetCatalog / inherit）。
    // ob：shell.objectBindings（按 objectId 索引的编辑投影）。

    // Qt 把嵌套 QVariantList 暴露为「类数组」QJSValue：Array.isArray 返回 false，但 typeof x.length === "number"。
    // 统一转换为原生 JS 数组，供保真保存与缓存同步使用（避免误判为非数组而跳过）。
    function asNativeArray(x) {
        if (!x) return []
        if (Array.isArray(x)) return x.slice()
        if (typeof x.length === "number") { const o = []; for (let i = 0; i < x.length; ++i) o.push(x[i]); return o }
        return []
    }

    function mergeBindingsForSave(item, ob) {
        const obj = ob || {}
        const u0 = obj[item.id]
        // #3073 任务一：编辑投影未初始化（页面未访问 / 从未编辑）→ 持久化绑定必须原样保留，
        // 不得误判为显式解绑。与「显式置空投影」(u0 为 [] 数组) 严格区分：后者才是用户主动解除全部绑定。
        // 旧版以 persisted item.bindings 反推 unbind 集合，会把未编辑页面（含未知字段）的既有绑定/回退项丢弃。
        if (u0 === undefined) {
            const pers = asNativeArray(item.bindingModels)
            const persisted = asNativeArray(item.loadedBindingModels)
            return (pers.length ? pers : persisted).slice()
        }
        const user = root.asNativeArray(u0)
        // #1177 ENG-P0：基线取纯载入态 loadedBindingModels（与有效视图 bindingModels 分离），
        // 避免编辑/解绑后把「合并结果」误当作基线再次合并，导致解除后旧数据复活或重复叠加。
        const base = (item.loadedBindingModels && typeof item.loadedBindingModels.length === "number") ? item.loadedBindingModels
            : (item.bindingModels && typeof item.bindingModels.length === "number") ? item.bindingModels : []
        // #3073 任务一：unbind 判定仅基于「载入时即属用户编辑投影的 tp 集合」(loadedBoundTps/_loadedBoundTps)，
        // 绝不回退到 persisted item.bindings 反推——后者会把未编辑页面的既有绑定误判为已解除而被丢弃或回退。
        const loadedUserTps = ((item.loadedBoundTps && typeof item.loadedBoundTps.length === "number") ? item.loadedBoundTps
            : (item._loadedBoundTps && typeof item._loadedBoundTps.length === "number") ? item._loadedBoundTps
            : [])
        const byTp = {}
        for (let i = 0; i < base.length; ++i) { const m = base[i]; if (m && m.targetProperty) byTp[m.targetProperty] = { base: m } }
        for (let i = 0; i < user.length; ++i) { const b = user[i]; if (b && b.targetProperty) { if (!byTp[b.targetProperty]) byTp[b.targetProperty] = {} } }
        const findUser = function (tp) { for (let i = 0; i < user.length; ++i) if (user[i] && user[i].targetProperty === tp) return user[i]; return null }
        const out = []
        for (const tp in byTp) {
            const e = byTp[tp]
            const userB = findUser(tp)
            if (userB) {
                const baseM = e.base || {}
                const model = {}
                for (const k in baseM) model[k] = baseM[k]   // 保留 id/transform/options/未知扩展
                model.id = baseM.id || (item.id + "-binding-" + tp)
                model.sourceRef = userB.sourceRef
                if (userB.sourceType) model.sourceType = userB.sourceType
                else if (!model.sourceType) model.sourceType = "tag"
                // Empty is the explicit default-value-path selection in the
                // editor; the persisted executable model names it explicitly.
                const path = (userB.sourcePath !== undefined && userB.sourcePath !== null)
                    ? userB.sourcePath : baseM.sourcePath
                model.sourcePath = (path === undefined || path === null || path === "") ? "value" : path
                model.targetProperty = tp
                if (typeof userB.enabled === "boolean") model.enabled = userB.enabled
                if (userB.transformExpression !== undefined) model.transformExpression = userB.transformExpression
                const opts = (baseM.options && typeof baseM.options === "object") ? Object.assign({}, baseM.options) : {}
                // #3073 R2/R3：valueType 与 fallback 必须作为「原子对」一起判定/写入。
                // 判定用「生效类型」= 显式提供的 valueType 或继承的正式类型；若只改了类型
                // 却留下不兼容的旧 fallback，同样会形成自相矛盾的 canonical 数据。
                // 不做数字字符串猜测（合法字符串 "12" 不被悄悄转回数值）。
                const pendingVt = (userB.valueType !== undefined) ? userB.valueType : opts.valueType
                const existingFb = (opts.fallback !== undefined) ? opts.fallback : opts.fallbackValue
                const hasNewFb = (userB.fallbackValue !== undefined)
                const candidateFb = hasNewFb ? userB.fallbackValue : existingFb
                if (root.fallbackTypeCompatible(pendingVt, candidateFb)) {
                    if (userB.valueType !== undefined) opts.valueType = userB.valueType
                    if (hasNewFb) {
                        opts.fallbackValue = candidateFb
                        opts.fallback = candidateFb
                    }
                }
                model.options = opts
                out.push(model)
            } else {
                // #3073 R3：解除用户覆盖后的即时态与重开态必须一致。
                // 可继承资产实例（fromAssetCatalog 且未冻结）按已批准语义回退到类型默认：
                // 解除只是移除用户覆盖，不能让绑定在编辑器当前态暂时消失、重开时又被
                // mapItems 重新物化出来。类型默认持久化进 canonical bindingModels，
                // 重开后不会二次补默认，也不会"自动恢复"用户覆盖。
                const inheritable = !!item.fromAssetCatalog && item.inherit !== false
                if (inheritable && loadedUserTps.indexOf(tp) >= 0) {
                    const def = root.typeDefaultBindingFor(item, tp)
                    if (def) {
                        // 只回退 sourceRef 到类型默认；实例/类型模型的正式契约
                        // （options.valueType、transformExpression、enabled、未知扩展、稳定 id）
                        // 必须原样保留，否则解除覆盖会丢掉类型约束，后续 bindings 编辑无硬约束。
                        const restored = Object.assign({}, def)
                        const keep = e.base || {}
                        for (const k in keep) {
                            if (k === "sourceRef") continue
                            restored[k] = keep[k]
                        }
                        out.push(restored)
                        continue
                    }
                }
                // 非继承对象：载入时即用户绑定而今被解除 → 丢弃（避免重开复活）。
                if (loadedUserTps.indexOf(tp) >= 0) continue
                if (e.base) out.push(e.base)
            }
        }
        return out
    }
    // One binding projection for authoritative-page save and validation.
    // Only a present overlay expresses an edit/explicit unbind; absent entries
    // preserve the canonical fields without interpreting them as user deletion.
    function bindingFieldsForProjection(item, overlays, identityCounts) {
        const counts = identityCounts || root.bindingIdentityIndex
        const overlay = (counts.get(String(item.id || "")) || 0) > 1
            ? undefined : (overlays || {})[item.id]
        const fields = {}
        if (overlay === undefined) {
            if (item.bindingModels !== undefined) fields.bindingModels = item.bindingModels
            if (item.bindings !== undefined) fields.bindings = item.bindings
            return fields
        }
        const baseline = Object.assign({}, item)
        if (baseline.loadedBoundTps === undefined && baseline._loadedBoundTps === undefined) {
            baseline.loadedBoundTps = root.asNativeArray(item.bindings).filter(function(b) {
                return b && b.targetProperty
            }).map(function(b) { return b.targetProperty })
        }
        fields.bindingModels = root.mergeBindingsForSave(baseline, overlays)
        fields.bindings = root.asNativeArray(overlay)
        return fields
    }
    // #3073 任务二验证辅助：返回 _loadedPages 中指定 item 的 loadedBoundTps（原生数组）。
    // 用于确认画布卸载（bindings）时 Fix C 的 _loadedPages 缓存分支仍能同步 loadedBoundTps——
    // 该分支处理 Qt 嵌套 QVariantList 的 array-like 结构，旧版 Array.isArray 会跳过，导致同步失败。
    function loadedBoundTpsForItem(itemId) {
        const np = root._loadedPages || []
        for (let i = 0; i < np.length; ++i) {
            const items = np[i] && np[i].items
            if (!items || typeof items.length !== "number") continue
            for (let j = 0; j < items.length; ++j) {
                if (items[j] && items[j].id === itemId) {
                    const lt = items[j].loadedBoundTps
                    return (lt && typeof lt.length === "number") ? asNativeArray(lt) : []
                }
            }
        }
        return []
    }
    // #1177 P0-4 验证辅助：以 JSON 字符串构造真实 JS 对象后驱动 mergeBindingsForSave，
    // 返回合并结果 JSON（避免 C++↔QML 复杂嵌套对象传参的 marshaling 不确定性）。
    function mergeBindingsForSaveFromJson(baseJson, obJson) {
        const base = JSON.parse(baseJson)
        const ob = JSON.parse(obJson)
        return JSON.stringify(mergeBindingsForSave({ id: "obj-p4", loadedBindingModels: base }, ob))
    }
    // #3073 任务一反例辅助：构造「编辑投影未初始化(u0===undefined) + 持久化 bindings 存在」的 item，
    // 驱动真实 mergeBindingsForSave。注意：bindings 参数仅用于复现旧版触发条件（旧版 loadedUserTps 会
    // 回退到 persisted item.bindings 反推 unbind 集合）；新版短路分支只读 bindingModels/loadedBindingModels，
    // 不会消费 bindings。bindings 经 JSON.parse 为原生数组，精确复现审查点描述的触发条件（红→绿对比）。
    function mergeBindingsForSaveWithBindingsFromJson(baseJson, obJson, bindingsJson) {
        const base = JSON.parse(baseJson)
        const ob = JSON.parse(obJson)
        const bindings = JSON.parse(bindingsJson)
        return JSON.stringify(mergeBindingsForSave(
            { id: "obj-review", loadedBindingModels: base, bindingModels: base, bindings: bindings }, ob))
    }
    // #1177 ENG-P0/Fix-D：跨页保存——壳持有全部工程页面缓存；把 shell.objectBindings 编辑投影
    // 合并进每个页面各 widget 的 bindingModels（基线+增量），经控制器真实落盘 .hy。
    // 画布被 Loader 销毁（停留在 bindings 等页）时仍能为画布页持久化 Binding 编辑。
    function commitProject(savePath) {
        if (!projectDocumentController || !savePath) {
            root.showStatus("保存失败：无工程会话或路径")
            return false
        }
        const ctrl = projectDocumentController
        // #1177 P0-1/P0-3：仅当存在有效工程会话、目标路径属于当前工程、且页面缓存归属一致时才保存；
        // 禁止保存尚未加载完成或把工程 A 的页面缓存写入工程 B。
        const cur = root.currentProject || {}
        if (!cur.projectId) {
            root.showStatus("保存失败：尚无有效工程会话")
            return false
        }
        // #3073 R2 质量门：缓存归属必须「已建立且精确匹配」。旧版只在归属非空且不匹配时
        // 拦截，导致新建工程/失败回滚/尚未 ready 时（_loadedPages 非空但归属为空）可把
        // 工程 A 的页面缓存写进工程 B。这里改为 fail-closed。
        if (!root.projectReady) {
            root.showStatus("保存失败：工程会话尚未就绪")
            return false
        }
        if (root._loadedPagesProjectId.length === 0 || root._loadedPagesProjectId !== cur.projectId) {
            root.showStatus("保存失败：页面缓存与当前工程不一致")
            return false
        }
        // #3073 R2 质量门：目标路径必须确实是当前工程已打开/保存的路径。
        // 否则把工程 A 的页面缓存写进一个全新的 B 文件会绕过身份比对（首次提交无 previous）。
        const ownerPath = (root.currentProjectFilePath || "").toString()
        if (ownerPath.length === 0 || String(savePath) !== ownerPath) {
            root.showStatus("保存失败：目标路径不属于当前工程")
            return false
        }
        const hasAuthority = ctrl.hasEditingSession
                && (typeof ctrl.applyUiProjectionPatch === "function")
                && (typeof ctrl.saveEditingProject === "function")
        const authority = hasAuthority ? (ctrl.editingDocument || {}).project : null
        if (hasAuthority && (!authority || String(authority.projectId || "") !== String(cur.projectId))) {
            root.showStatus("保存失败：当前编辑工程身份不一致")
            return false
        }
        // Newly inserted/removed pages and kit members may not exist in the
        // last visited canvas cache. Enumerate the live authority on every save.
        const srcPages = root.asNativeArray(hasAuthority ? authority.pages : root._loadedPages)
        if (srcPages.length === 0) {
            root.showStatus("保存失败：尚无已加载的页面")
            return false
        }
        if (root.ambiguousBindingOverlayId(srcPages)) {
            root.showStatus("保存失败：跨画面重复图元身份存在未定位的绑定编辑，原工程未修改")
            return false
        }
        const counts = root.bindingIdentityCounts(srcPages)
        const pages = srcPages.map(function (pg) {
            const items = root.asNativeArray(pg.items).map(function (it) {
                if (!it || typeof it !== "object") return { saved: it, cached: it }
                const fields = root.bindingFieldsForProjection(it, root.objectBindings, counts)
                const cleanIt = Object.assign({}, it)
                delete cleanIt.loadedBoundTps
                delete cleanIt.loadedBindingModels
                delete cleanIt._loadedBoundTps
                const saved = Object.assign({}, cleanIt, fields)
                const loadedTps = root.asNativeArray(saved.bindings).filter(function(b) {
                    return b && b.targetProperty
                }).map(function(b) { return b.targetProperty })
                return {
                    saved: saved,
                    cached: Object.assign({}, saved, {
                        loadedBoundTps: loadedTps,
                        loadedBindingModels: root.asNativeArray(saved.bindingModels)
                    })
                }
            })
            return {
                saved: Object.assign({}, pg, { items: items.map(function (e) { return e.saved }) }),
                cached: Object.assign({}, pg, { items: items.map(function (e) { return e.cached }) })
            }
        })
        const document = {
            project: {
                projectId: cur.projectId,
                name: (cur.name && cur.name.length > 0) ? cur.name : "Designer工程",
                pages: pages.length > 0 ? pages.map(function (p) { return p.saved }) : srcPages
                // 点位定义不经保存补丁回写：addEditingTag 已写入权威，
                // applyUiProjectionPatch 明确拒绝 tags 整表覆盖。
            }
        }
        // 部署目标：仅当工程已有合法 target 或用户在界面明确选择过才写入保存投影。
        // 显示默认值（explicit=false）不携带 target，避免"只改别的字段"向旧工程发明事实。
        if (root.projectTargetExplicit) document.project.target = root.projectTarget
        // 主题：仅当用户明确在 projectSettings 改过 Theme 且当前工程 theme 形态可编辑时才提交补丁。
        // 旧工程的字符串/数组/缺失 theme 不因无关编辑被暗中改写；未编辑也不携带虚构补丁。
        if (root.projectThemeEdited && root.projectThemeEditable) {
            document.project.theme = { designerThemeIndex: root.projectThemeIndex }
            document.project.themeEdited = true   // 瞬态用户意图标记，不写入 canonical
        }
        // #1177 组态编辑：跨页保存同样只提交受控补丁（按 pageId/objectId 合并），
        // 由 Controller 当前权威直接落盘；画布卸载时 stale 缓存不得整份覆盖权威。
        // 无编辑会话（新建工程 / 旧宿主 / 测试替身）回退既有 saveProject 契约；
        // 有会话时只提交受控补丁，由 Controller 当前权威落盘。

        const rev = (typeof ctrl.editingRevision === "number") ? ctrl.editingRevision : -1
        // 仅无权威回退路径携带 QML 投影 tags；权威路径由 addEditingTag 写入，
        // 保存补丁不得整表回写缓存，避免抹平 canonical 事实。
        if (!hasAuthority) document.project.tags = root.projectTags
        const ok = hasAuthority
                ? (ctrl.applyUiProjectionPatch(document, rev) && ctrl.saveEditingProject(savePath))
                : ctrl.saveProject(savePath, document)
        if (ok) {
            root.projectDirty = false   // #1177 P0-B Task1：保存成功清除未保存标记
            root.recordProjectAccess(String(cur.projectId),
                String((root.currentProject && root.currentProject.name) || ""),
                String(root.currentProjectFilePath || ""))
            root.projectThemeEdited = false  // Theme 补丁已落盘，清除一次性编辑标记
            if (hasAuthority) root.refreshProjectMetadata(ctrl.editingDocument)
            if (pages.length > 0) { root._loadedPages = pages.map(function (p) { return p.cached }); root._loadedPagesProjectId = cur.projectId }
            root.showStatus("已保存：" + savePath)
        } else {
            const le = projectDocumentController.lastError
            const detail = (typeof le === "function") ? le.call(projectDocumentController) : le
            root.showStatus("保存失败：" + (detail ? detail : "IO/权限错误"))
        }
        return ok
    }
    // #1177 U3 / ENG-P0：主工具栏「保存」→ 真实落盘 .hy。
    // 始终刷新画布页缓存（合并 objectBindings），使停留在 bindings 等其它页时也能持久化 Binding 编辑。
    // F-08：真实「另存为」——切换壳级保存路径后复用既有保存链（quality gate 仍按 currentProjectFilePath 校验）。
    function requestSaveProjectFile() {
        if (!root.currentProject || !root.currentProject.projectId) {
            root.showStatus("请先新建或打开工程，再另存。")
            return
        }
        saveAsFileDialog.open()
    }
    function saveProjectToPath(filePath) {
        if (!projectDocumentController || !filePath) {
            root.showStatus("另存失败：未选择有效文件")
            return false
        }
        let path = String(filePath)
        if (path.length > 0 && path.slice(-3).toLowerCase() !== ".hy") path += ".hy"
        const source = String(root.currentProjectFilePath || "")
        if (!source) { root.showStatus("另存失败：当前工程尚无保存位置"); return false }
        // 先把当前编辑按既有权威路径完整落盘（目标已有 canonical baseline，
        // 保留全部模型 slot），再字节级复制到用户位置，最后切换保存目标。
        if (!root.saveActivePage()) { root.showStatus("另存失败：当前工程保存失败"); return false }
        if (source === path) { root.showStatus("工程已保存到 " + path); return true }
        // 全新路径若走 QML 投影「首次保存」，saveProject 只携带
        // objects/presentation/data/monitoring 四个 slot，会静默丢失对象类型/
        // 应用定义/应用实例（试用实测数据丢失）。复用 C++ 工程副本契约按字节保真。
        const copy = projectDocumentController.exportEngineeringCopy(source, path)
        if (!copy || !copy.ok) {
            root.showStatus("另存失败：" + String((copy && copy.error) || "无法写入目标位置"))
            return false
        }
        root.currentProjectFilePath = path
        root.recordProjectAccess(String((root.currentProject || {}).projectId || ""),
            String((root.currentProject || {}).name || ""), path)
        root.showStatus("工程已另存到 " + path)
        return true
    }
    function saveActivePage() {
        if (root.ambiguousBindingOverlayId()) {
            root.showStatus("保存失败：跨画面重复图元身份存在未定位的绑定编辑，原工程未修改")
            return false
        }
        // #1177 ENG-P0/Fix-D：保存路径优先用壳持有的 currentProjectFilePath（测试/EnsureCurrentProject 已设为目标路径），
        // 而非壳未声明的 projectSourcePath（画布才经 binding 持有）。回退到 projectSourcePath/canvasProjectPath。
        const savePath = (root.currentProjectFilePath && root.currentProjectFilePath.length > 0)
            ? root.currentProjectFilePath
            : (root.projectSourcePath && root.projectSourcePath.length > 0) ? root.projectSourcePath
            : root.canvasProjectPath
        // #1177 ENG-P0：画布页索引来自画布组件自身的 currentPageIndex（已声明且随页签同步），
        // 不再经未声明的 _canvasPageIdx 中转（其写入会因属性不存在而抛错，曾导致 loadCanvasLayout 中断）。
        const canvasItem = pageHost.item
        const ci = (canvasItem && typeof canvasItem.currentPageIndex === "number") ? canvasItem.currentPageIndex : -1
        if (typeof ci === "number" && ci >= 0 && ci < (root._loadedPages || []).length) {
            const pg = root._loadedPages[ci] || {}
            const items = pg.items || []
            const merged = items.map(function (it) {
                return root.bindingOverlayIdentityUnique(it.id)
                    ? Object.assign({}, it, { bindingModels: root.mergeBindingsForSave(it, root.objectBindings) })
                    : it
            })
            const np = (root._loadedPages || []).slice()
            np[ci] = Object.assign({}, pg, { items: merged })
            root._loadedPages = np
        }
        const it = pageHost.item
        if (it && typeof it.saveCanvasLayout === "function") {
            const ok = it.saveCanvasLayout()
            if (ok) {
                root.projectDirty = false
                root.projectThemeEdited = false
                // F-08：画布保存链同样记录真实文件位置，保证最近列表按当前路径恢复。
                root.recordProjectAccess(String((root.currentProject || {}).projectId || ""),
                    String((root.currentProject || {}).name || ""),
                    String(root.currentProjectFilePath || ""))
            }
            root.refreshProjectStructure()   // #1177 包 C：保存后刷新真实画面/数据源
            return ok
        }
        // 活动页非画布（如 bindings）：画布页已刷新，直接提交全部页面。
        return root.commitProject(savePath)
    }
    // #1177 闭环：真实「新建工程」——经唯一持久化 Authority 创建新 canonical 工程身份（.hy），
    // 切换当前工程并进入画布；不再以跳到模板页代替真实创建。
    // #1177 闭环：进入 canvas 时按需从 .hy 载入画布——仅当工程身份变化（_canvasLoadedProjectId
    // 与当前 projectId 不同）才载入，既保证「重开核对」恢复几何/绑定，又不冲掉内存未保存编辑。
    // #1177：待放置组件/套件在画布就绪后注入（且位于载入之后，避免被覆盖）。
    function applyPendingCanvasInserts(it) {
        // 左栏资产点击只进入放置状态；真正落位由画布点击/拖放完成，取消不产生工程修改。
        if (root.pendingCanvasArmPlacement && root.pendingCanvasWidgetLabel !== "") {
            if (it && typeof it.armAsset === "function") {
                const canPlace = !!it.hasProject && !!it.pageModel
                    && it.currentPageIndex >= 0 && it.currentPageIndex < it.pageModel.length
                if (canPlace) it.armAsset(root.pendingCanvasWidgetInfo)
                else root.showStatus("请先选择或创建画面，再放置资产")
                // 取消/无有效画面均清理待放置意图，不产生工程修改、不隐式换画面。
                root.pendingCanvasWidgetLabel = ""
                root.pendingCanvasObjectId = ""
                root.pendingCanvasWidgetInfo = ({})
                root.pendingCanvasArmPlacement = false
            }
            return
        }
        // #1177 缺陷修复：仅在真正注入成功时才清空待放置状态。
        // 首次进入 canvas 时 Loader 尚未完成换页，此处的 it 可能仍是上一页（无 addCanvasWidget）；
        // 若此时无条件清空，用户双击插入的图元会被静默丢弃（真机可复现）。
        // 保留 pending 后，pageHost.onLoaded 的 ensureCanvasLoaded 会再次调用本函数完成注入。
        if (root.pendingCanvasWidgetLabel !== "") {
            if (it && typeof it.addCanvasWidget === "function") {
                it.addCanvasWidget(root.pendingCanvasWidgetLabel, 240, 150, root.pendingCanvasObjectId, root.pendingCanvasWidgetInfo)
                root.pendingCanvasWidgetLabel = ""
                root.pendingCanvasObjectId = ""
                root.pendingCanvasWidgetInfo = {}
                root.projectDirty = true   // #1177 P0-B Task1：注入组件即产生未保存修改
            }
        }
        if (root.pendingCanvasKitInfo && root.pendingCanvasKitInfo.componentIds
                && root.pendingCanvasKitInfo.componentIds.length > 0) {
            if (it && typeof it.addCanvasKit === "function") {
                // Keep the pending user intent on failure. The canvas kit
                // insertion preflights every asset and returns false when
                // nothing was created; a failed placement is not a dirty edit.
                if (it.addCanvasKit(root.pendingCanvasKitInfo, 120, 90)) {
                    root.pendingCanvasKitInfo = {}
                    root.projectDirty = true
                }
            }
        }
    }
    // 画布是工程的投影，不是会话权威：工程读取/合法性核验/编辑会话在 openProjectAt/_doOpen
    // 中完成（见 _doOpen）。此处只负责把已就绪的工程投影到画布；画布渲染失败仅报告，
    // 不再回滚已敲定的工程会话——「打开失败」由 loadProject fail-closed 在打开层拦截。
    function ensureCanvasLoaded() {
        if (!root.canvasActive) return
        if (!root.projectReady || !root.currentProject || !root.currentProject.projectId) return
        const it = pageHost.item
        // Loader 在工作区导航后可能新建画布对象；仅比较工程 ID 会漏掉这个新实例。
        const canvasNeedsLoad = it && (!it._loadedPages || it._loadedPages.length === 0)
        if (it && typeof it.loadCanvasLayout === "function"
                && (root._canvasLoadedProjectId !== root.currentProject.projectId || canvasNeedsLoad)) {
            const ok = it.loadCanvasLayout()
            if (ok) {
                root._canvasLoadedProjectId = root.currentProject.projectId
            } else {
                // 工程会话保持有效（合法工程来自 loadProject）；仅报告画布投影错误。
                root.showStatus("画面投影失败：" + (root.currentProject.name || "") + "（工程已打开）")
            }
        }
        // 无论是否重新载入，待放置组件/套件都在画布就绪后注入（位于载入之后，避免被覆盖）。
        applyPendingCanvasInserts(it)
    }
    function createAndOpenNewProject(name) {
        if (!projectDocumentController) return
        let p = {}
        try { p = projectDocumentController.createProject(name || "未命名工程", "原型优先演示工程", "designer") || {} } catch (e) { p = {} }
        // Only clear the old editor when creation actually succeeds. A failed
        // create must not erase the still-open project's tags or bindings.
        if (p && p.projectId) {
            root.rememberWorkContext()
            root.objectBindings = ({})
            root.projectTags = []
            root.lastCanvasWidgets = []
            root.selectedObjectId = ""
            root.selectedObjectBindableProperties = []
            root.selectedObjectLabel = ""
            root._canvasLoadedProjectId = ""
            root._loadedPages = []
            root._loadedPagesProjectId = ""
            root.currentProject = { projectId: p.projectId, name: p.name, status: p.status || "" }
            root.currentProjectFilePath = projectDocumentController.projectFilePath(p.projectId)
            // 新工程没有历史 theme/target 形态：回到可编辑默认态，不继承上一工程的显式标记。
            root.projectTarget = "Designer"
            root.projectTargetExplicit = false
            root.projectThemeIndex = 0
            root.projectThemeEditable = true
            root.projectThemeEdited = false
            root.refreshProjectMetadata(p)
            // #1177 决策①：新建空白 Designer 工程时播种一张可编辑的空白画面
            //（稳定 id / 默认名称"画面 1" / 空 items / 对应 entryPageId）。
            // 边界：仅此"新建工程"路径——已有工程的合法零页面状态不受影响；
            // syncEditingPageItems 仍拒绝未知页面 id（不在同步期暗中建页）。
            // 通过公开的编辑会话 API 建立，使新建与保存/载入走同一条权威路径。
            {
                const pid = p.projectId
                const firstPage = {
                    id: "page-1",
                    title: "画面 1",
                    width: 1920,
                    height: 1080,
                    layoutPath: "",
                    componentIds: [],
                    items: []
                }
                const seedDoc = {
                    project: {
                        projectId: pid,
                        name: p.name,
                        status: p.status || "Draft",
                        entryPageId: "page-1",
                        designResolution: { width: 1920, height: 1080 },
                        pages: [firstPage]
                    }
                }
                // 只建立编辑会话（不写盘）：保持「新建不落盘、首次保存才落盘」契约；
                // 画布经 loadProject 的「会话回退」读取该默认画面。
                const sessionReady = (typeof projectDocumentController.beginEditing === "function")
                    ? projectDocumentController.beginEditing(seedDoc) : false
                if (!sessionReady) {
                    // 建立编辑会话失败：不得宣称新工程就绪。保持上一工程/入口态并明确报错。
                    root.showStatus("新建工程失败：无法建立编辑会话"
                        + ((projectDocumentController && projectDocumentController.lastError)
                           ? "（" + projectDocumentController.lastError + "）" : ""))
                    return
                }
                // The first page already belongs to the C++ editing authority.
                // Project Overview -> Save must work before canvas is ever opened.
                root._loadedPages = [firstPage]
                root._loadedPagesProjectId = pid
            }
            root.projectReady = true
            root.projectDirty = false   // 新建工程为干净状态
            root.pendingCanvasPageId = ""      // 清旧工程的待打开画面请求
            root.resetValidationState()        // 新建工程不继承旧验证成功/时间（任务 C）
            root.refreshRecentProjects()
            root.refreshProjectStructure()   // #1177 包 C：新建工程同步（未保存时为真实空结构）
            // #1177 基线对齐（HY-UX-DES-002）：新建工程先进入 projectOverview 项目驾驶舱。
            // 「显式选择模板后进入画布 canvas」的路径保留在各入口 onBuild*Requested 中。
            root.openTabs = []
            root.objectTabs = []
            root.bindingEditorContext = null
            root.bindingDocumentGeneration += 1
            root.clearTypedSelection()
            root.lastSessionByPage = ({})
            root.lastPageByWorkspace = ({})
            root.activeSessionKey = "page|projectOverview"
            root.activatePage("projectOverview")
            root.lastPageByWorkspace = ({ "project": "projectOverview" })
        } else {
            root.showStatus("新建工程失败：未获得工程身份")
        }
    }
    // 真实「打开工程」——控制器 loadProject 在打开层核验并切到工程概览（projectOverview）；
    // 用户从概览进入主画面时 ensureCanvasLoaded 按工程身份投影画布（_canvasLoadedProjectId 守卫）。
    // #1177 P0-B Task1：openProjectAt 为调度入口——存在未保存修改时先进入 保存/放弃/取消 确认；
    // 实际打开逻辑见 _doOpen。
    function openRecentProject(filePath) {
        // 恢复策略绑定到本次打开请求；所有取消/失败路径统一清理，避免污染后续普通打开。
        root.openConfirm = {
            active: true, action: "open", filePath: filePath, label: filePath,
            needConfirm: !!(root.currentProject && root.currentProject.projectId && root.projectDirty),
            restoreContext: true
        }
        return root._doPendingOpen()
    }
    // 最近记录使用稳定记录身份；再次验证实际文件并在Controller打开事务内验真实工程ID。
    function openRecentRecord(recordKey) {
        const rec = root.readRecentHistory()[String(recordKey || "")]
        if (!rec || Recent.availability(rec.path, root.recentPathExists) !== true) {
            root.lastOpenError = "最近工程文件不可用，请检查位置或重新选择工程文件"
            root.showStatus(root.lastOpenError)
            root.refreshRecentProjects()
            return false
        }
        root.openConfirm = {
            active: true, action: "open", filePath: rec.path, label: rec.path,
            needConfirm: !!(root.currentProject && root.currentProject.projectId && root.projectDirty),
            restoreContext: true, expectedRecentId: String(rec.projectId)
        }
        return root._doPendingOpen()
    }
    // 普通打开：不恢复上次工作上下文，从工程概览进入（与「继续最近工程」语义分离）。
    function openProjectAt(filePath) {
        if (!projectDocumentController || !filePath) return false
        root.openConfirm = {
            active: true, action: "open", filePath: filePath, label: filePath,
            needConfirm: !!(root.currentProject && root.currentProject.projectId && root.projectDirty),
            restoreContext: false
        }
        return root._doPendingOpen()
    }
    // 依据本次请求的 needConfirm 决定是否先弹保存确认；不依赖任何跨调用残留标志。
    function _doPendingOpen() {
        if (root.openConfirm.needConfirm) return false   // 已在 openConfirm 中等待用户决定
        const target = root.openConfirm.filePath
        const restore = !!root.openConfirm.restoreContext
        const expectedRecentId = String(root.openConfirm.expectedRecentId || "")
        // 无需确认：立即清除确认状态，避免 modal 确认弹窗残留阻挡后续真实鼠标点击。
        root.openConfirm = { active: false, action: "", filePath: "", label: "", needConfirm: false, restoreContext: false }
        return root._doOpenWithIdentity(target, restore, expectedRecentId)
    }
    // #1177 P0-B：新建工程入口（受未保存修改保护）。dirty 时先进入 保存/放弃/取消 确认，
    // 不调用 createAndOpenNewProject 绕过保护；仅在确认后才真正新建。
    function requestNewProject(name) {
        if (root.currentProject && root.currentProject.projectId && root.projectDirty) {
            root._pendingNewName = name || "未命名工程"
            root.openConfirm = { active: true, action: "new", filePath: "", label: root._pendingNewName }
            return false
        }
        root.createAndOpenNewProject(name)
        return true
    }
    // #1177 P0-B：进程退出前保护。dirty 时先进入 保存/放弃/取消 确认；onClosing 亦会触发本确认。
    function requestExit() {
        if (root.currentProject && root.currentProject.projectId && root.projectDirty) {
            root.openConfirm = { active: true, action: "exit", filePath: "", label: "" }
            return false
        }
        root.rememberWorkContext()
        return true
    }
    // #1177 P0-B Task1：用户选择「取消」→ 保留当前工程（含未保存修改），不执行待定动作（含退出则保持应用打开）。
    function confirmOpenCancel() {
        // 取消：不执行待定动作；恢复策略随本次请求一起作废，杜绝残留污染普通打开。
        root.openConfirm = { active: false, action: "", filePath: "", label: "", needConfirm: false, restoreContext: false }
    }
    // #1177 P0-B Task1：用户选择「放弃」→ 不保存，直接执行待定动作（打开目标 / 新建 / 退出）。
    function confirmOpenDiscard() {
        const pending = root.openConfirm
        const act = pending.action
        const f = pending.filePath
        const restoreContext = !!pending.restoreContext
        root.openConfirm = { active: false, action: "", filePath: "", label: "", needConfirm: false, restoreContext: false }
        root.forgetCurrentProjectBindingForms()
        root._performPendingActionWithIdentity(act, f, restoreContext, String(pending.expectedRecentId || ""))
    }
    // #1177 P0-B Task1：用户选择「保存」→ 先保存当前工程；只有保存确实成功才执行待定动作，否则保留原工程并报错。
    function confirmOpenSave() {
        const pending = root.openConfirm
        const act = pending.action
        const f = pending.filePath
        const restoreContext = !!pending.restoreContext
        root.openConfirm = { active: false, action: "", filePath: "", label: "", needConfirm: false, restoreContext: false }
        const ok = root.saveActivePage()   // 真实落盘；成功会清 projectDirty 并返回 true
        if (!ok) {
            // #1177 P0-B A：保存失败 → 保留原工程身份、全部未保存编辑、dirty 状态与用户上下文，明确报错，不执行待定动作。
            root.lastOpenError = "保存失败：未保存当前工程，已取消操作"
            root.showStatus(root.lastOpenError)
            return false
        }
        root._performPendingActionWithIdentity(act, f, restoreContext, String(pending.expectedRecentId || ""))
        return true
    }
    // #1177 P0-B：执行确认后的待定动作（打开 / 新建 / 退出）。
    function _performPendingAction(act, f, restoreContext) {
        return root._performPendingActionWithIdentity(act, f, restoreContext, "")
    }
    function _performPendingActionWithIdentity(act, f, restoreContext, expectedRecentId) {
        if (act === "open") {
            root._doOpenWithIdentity(f, !!restoreContext, expectedRecentId)
        } else if (act === "new") {
            root.createAndOpenNewProject(root._pendingNewName)
        } else if (act === "template") {
            root._doCreateFromTemplate(root._pendingTemplateKey, root._pendingTemplateName)
        } else if (act === "close") {
            root.closeCurrentProject()
        } else if (act === "exit") {
            root.rememberWorkContext()
            root._exitRequested = true
            root._allowClose = true
            if (root.allowRealQuit !== false) root.close()
        }
    }
    // 结构合法性：pages / 每页 items 必须是数组（或缺失=合法空）；字符串/对象等类型错误
    // 一律 fail-closed。此项此前寄生在画布 readList 中，现前移到打开层——合法性核验不依赖 canvas。
    function isArrayLike(x) {
        return (typeof x === "object") && (x !== null) && (typeof x.length === "number")
    }
    function projectDocumentStructurallyValid(doc) {
        if (!doc || !doc.project) return false
        const pages = doc.project.pages
        if (pages === undefined || pages === null) return true
        if (!root.isArrayLike(pages)) return false
        for (let i = 0; i < pages.length; ++i) {
            const pg = pages[i]
            if (!pg || typeof pg !== "object") return false
            const items = pg.items
            if (items === undefined || items === null) continue
            if (!root.isArrayLike(items)) return false
        }
        return true
    }
    // 实际打开逻辑（不含确认）。工程读取与合法性核验在打开层完成并 fail-closed：
    // 成功后立即建立编辑会话、敲定 projectReady 并落 projectOverview 工程概览；画布只是工程的投影，
    // 用户进入 canvas 时再按需载入，会话就绪不再依赖画布（见 ensureCanvasLoaded）。
    function _doOpen(filePath, restoreContext) {
        return root._doOpenWithIdentity(filePath, restoreContext, "")
    }
    function _doOpenWithIdentity(filePath, restoreContext, expectedRecentId) {
        if (!projectDocumentController || !filePath) return false
        const shouldRestoreContext = !!restoreContext
        // 打开事务：loadProject 会改用户目录/lastError/persistenceState。任何失败点在
        // C++ 权威层原子回滚全部内存状态（不标脏、不 emit、不清空失败原因），再设置本层错误。
        const txToken = (typeof projectDocumentController.beginOpenTransaction === "function")
            ? projectDocumentController.beginOpenTransaction() : -1
        const rollbackOpen = function (message) {
            if (txToken >= 0) projectDocumentController.rollbackOpenTransaction(txToken)
            root.lastOpenError = message
            root.showStatus(root.lastOpenError)
            return false
        }
        const doc = projectDocumentController.loadProject(filePath)
        if (!(doc && doc.project && doc.project.projectId)) {
            return rollbackOpen("打开失败：未读取到工程身份 " + filePath)
        }
        if (expectedRecentId && String(doc.project.projectId) !== expectedRecentId) {
            return rollbackOpen("打开失败：最近记录的工程身份与实际文件不一致，请重新选择工程文件 " + filePath)
        }
        if (!root.projectDocumentStructurallyValid(doc)) {
            return rollbackOpen("打开失败：工程画面/图元结构类型错误 " + filePath)
        }
        // 合法性已核验；用已读取的 doc 建立唯一编辑权威。beginEditing 失败则原子回滚。
        if (typeof projectDocumentController.beginEditing === "function"
                && !projectDocumentController.beginEditing(doc)) {
            return rollbackOpen("打开失败：无法建立编辑会话 " + filePath)
        }
        // 会话已敲定：提交事务快照（失败路径都已回滚，走到这里必然成功）。
        if (txToken >= 0) projectDocumentController.commitOpenTransaction(txToken)
        // 打开前记住上一工程的最后有效工作位置；工程事实仍只在 Controller。
        root.rememberWorkContext()
        // #1177 #5：打开前清空上一工程遗留的跨页状态，避免状态污染。
        root.pendingCanvasWidgetLabel = ""
        root.pendingCanvasObjectId = ""
        root.pendingCanvasWidgetInfo = ({})
        root.pendingCanvasKitInfo = ({})
        root.pendingCanvasArmPlacement = false
        // 清理过期待定意图：工程切换后任何针对上一工程的画面删除/定位都不得残留。
        root.pendingScreenDelete = ({})
        root.activeScreenId = ""
        root.objectBindings = ({})
        root.selectedObjectId = ""
        root.objectTabs = []              // I2：工程切换清除上一工程的对象页签身份
        root.clearTypedSelection()
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        // 打开/恢复与新建工程同样必须建立跨页保存缓存：commitProject 的 fail-closed
        // 质量门要求 _loadedPagesProjectId 精确匹配当前工程身份、且已有页面缓存。
        // 此前这里只清空不重建，导致任何「打开/最近列表恢复」的工程保存与另存为
        // 都静默失败（用户从概览页保存也不落盘）。事实来源仍是刚读取的 canonical doc。
        root._loadedPages = root.asNativeArray(doc.project.pages)
        root._loadedPagesProjectId = String(doc.project.projectId || "")
        root._canvasLoadedProjectId = ""   // 强制画布在工程身份变化后重新载入
        // #1177 新建点位：点位定义来自同一份 canonical 工程文档（content.data.tags 的投影），
        // 不另建内存事实源；重开核对时由此恢复。doc 已由 beginEditing 交给 Controller。
        root.syncProjectTagsFromAuthority()
        // projectSettings 只读资料与同一份 canonical 文档同步刷新，保证显示与 .hy 一致。
        root.refreshProjectMetadata(doc)
        // 立即写入新工程身份，使进入 canvas 后 ensureCanvasLoaded 可推进；projectReady 待画布载入成功再置 true（#1177 #3）。
        root.currentProject = { projectId: doc.project.projectId, name: doc.project.name, status: "" }
        root.currentProjectFilePath = filePath
        // 部署目标随 canonical presentation 读回。合法值→显示且 explicit=true（已有事实）；
        // 缺失/非法→显示默认 "Designer" 但 explicit=false（未显式选择，保存不发明新事实）。
        {
            const t = doc.project.target
            const validTargets = ["Designer", "Runtime Preview", "Touch HMI"]
            if (typeof t === "string" && validTargets.indexOf(t) >= 0) {
                root.projectTarget = t
                root.projectTargetExplicit = true
            } else {
                root.projectTarget = "Designer"
                root.projectTargetExplicit = false
            }
            // 主题保型读回：只有合法结构化对象（index 为 0..2 整数）才可编辑；
            // 字符串/数组等历史形态只读保留，缺失时允许显式编辑新建。
            const th = doc.project.theme
            const hasThemeFact = (typeof th !== "undefined" && th !== null)
            const structured = hasThemeFact && typeof th === "object" && !Array.isArray(th)
            const idx = structured ? th.designerThemeIndex : undefined
            const idxOk = (typeof idx === "number" && idx >= 0 && idx <= 2
                && Math.floor(idx) === idx)
            root.projectThemeIndex = idxOk ? idx : 0
            root.projectThemeEditable = (!hasThemeFact) || idxOk
            root.projectThemeEdited = false
        }
        // 会话就绪在打开层敲定：工程已读取、身份有效、编辑权威已建立，不依赖画布是否可见。
        root.projectReady = true
        root.projectDirty = false   // 载入的工程与磁盘一致，未保存状态清零
        root.lastOpenError = ""
        root._canvasLoadedProjectId = ""   // 进 canvas 后由画布按需投影（复用本会话，不重读旧快照）
        root.pendingCanvasPageId = ""      // 清掉上一工程遗留的「打开主画面」请求，避免异步把新工程切回画布
        root._pendingProject = null
        root._preOpen = null
        root.resetValidationState()        // 新工程不继承旧验证成功/时间（任务 C）
        root.recordProjectAccess(String(doc.project.projectId), String(doc.project.name || ""), String(filePath || ""))
        root.refreshRecentProjects()
        root.refreshProjectStructure()     // projectOverview/projectStructure/pageManager 全工程事实来自刚建立的权威会话
        // I2：欢迎/新建是工程外临时入口，进入真实工程后不留在工作页签中。
        root.openTabs = []
        root.bindingDocumentGeneration += 1
        root.lastSessionByPage = ({})
        root.lastPageByWorkspace = ({})
        root.activeSessionKey = "page|projectOverview"
        root.bindingEditorContext = null
        root.activatePage("projectOverview")           // 首次着陆工程概览；主画面由概览入口按 entryPageId 进入
        root.lastPageByWorkspace = ({ "project": "projectOverview" })
        root.lastSessionByPage = ({})
        // 最近工程继续编辑：有可靠上次上下文时直接回到该工作位置，否则保留概览入口。
        if (shouldRestoreContext) root.restoreWorkContext(String(doc.project.projectId))
        return true
    }
    // #1177 闭环：真实「打开工程」经标准文件对话框由用户显式选择 .hy，再 openProjectAt 载入，
    // 绝不自动选取最近工程（避免未经确认自动打开）。对话框无工程会话时不可用。
    function requestOpenProjectFile() {
        if (typeof openProjectFileDialog !== "undefined" && openProjectFileDialog) openProjectFileDialog.open()
    }
    // #1177 工程副本导出：真实文件 + 真实 SHA-256，仅供归档/核对。
    // 明确不是 RuntimePackage。
    function exportEngineeringCopy(targetPath) {
        if (!projectDocumentController || !targetPath)
            return ({ ok: false, error: "缺少工程会话或目标路径" })
        const cur = root.currentProject || {}
        if (!root.projectReady || !cur.projectId)
            return ({ ok: false, error: "工程会话尚未就绪" })
        if (root.projectDirty)
            return ({ ok: false, error: "存在未保存修改：请先保存工程，再导出副本" })
        const source = root.currentProjectFilePath
        if (!source || String(source).length === 0)
            return ({ ok: false, error: "无法确定当前工程文件" })
        if (String(source) === String(targetPath))
            return ({ ok: false, error: "目标路径不能与源工程文件相同" })
        if (typeof projectDocumentController.exportEngineeringCopy !== "function")
            return ({ ok: false, error: "当前控制器不支持工程副本导出" })
        return projectDocumentController.exportEngineeringCopy(source, targetPath)
    }
    // #1177/#3077 正式发布链（publish 发布 UI）：把已保存 canonical 工程导出为真实 RuntimePackage
    // （huayan-runtime-package/1.0，含 contentHash + manifestJson），供独立 Runtime 接纳运行。
    // 与 CLI --export-runtime-package 共用同一 buildRuntimePackage，产出逐字节一致。
    // 签名/部署（Release Baseline→Snapshot→接纳/激活）属生产写入，按既有合同未在本动作内接线。
    function exportRuntimePackage(targetPath) {
        if (!projectDocumentController || !targetPath)
            return ({ ok: false, error: "缺少工程会话或目标路径" })
        const cur = root.currentProject || {}
        if (!root.projectReady || !cur.projectId)
            return ({ ok: false, error: "工程会话尚未就绪" })
        if (root.projectDirty)
            return ({ ok: false, error: "存在未保存修改：请先保存工程，再发布运行包" })
        const source = root.currentProjectFilePath
        if (!source || String(source).length === 0)
            return ({ ok: false, error: "无法确定当前工程文件" })
        if (String(source) === String(targetPath))
            return ({ ok: false, error: "目标路径不能与源工程文件相同" })
        if (typeof projectDocumentController.exportRuntimePackage !== "function")
            return ({ ok: false, error: "当前控制器不支持运行包导出" })
        return projectDocumentController.exportRuntimePackage(source, targetPath)
    }
    // PR #3097 B3 — publish formal DIRECTORY package: real verify-only publish chain.
    // Designer consumes a release bundle minted by the SEPARATE controlled signer
    // (--sign-release). It verifies with the embedded PUBLIC key only; a local
    // operator label is never a release authorization. The label-based legacy
    // controller method stays a RELEASE_APPROVAL_REQUIRED fail-closed gate.
    function publishFormalPackage(targetDir, bundlePath) {
        if (!projectDocumentController || !targetDir)
            return ({ ok: false, error: "缺少工程会话或正式发布目录" })
        const b = String(bundlePath || "").trim()
        if (b.length === 0)
            return ({ ok: false, errorCode: "RELEASE_APPROVAL_REQUIRED",
                      error: "正式发布需要受控签名器产出的已签名 release bundle" })
        const cur = root.currentProject || {}
        if (!root.projectReady || !cur.projectId)
            return ({ ok: false, error: "工程会话尚未就绪" })
        if (root.projectDirty)
            return ({ ok: false, error: "存在未保存修改：请先保存工程，再执行正式发布" })
        const source = root.currentProjectFilePath
        if (!source || String(source).length === 0)
            return ({ ok: false, error: "无法确定当前已保存的工程文件" })
        if (String(source) === String(targetDir))
            return ({ ok: false, error: "发布目录不能与源工程文件相同" })
        if (typeof projectDocumentController.publishSignedRuntimePackage !== "function")
            return ({ ok: false, error: "正式运行包发布控制器不可用" })
        return projectDocumentController.publishSignedRuntimePackage(source, targetDir, b)
    }
    // 历史只记录实际访问的项目/路径，不能作为工程事实；失效/未知状态保留供诊断。
    function refreshRecentProjects() {
        let list = []
        try { list = projectDocumentController.listProjects() } catch (e) { list = [] }
        root.recentMetadata = list
        root.recentProbeGeneration++
        // A new generation must not present previous results as freshly verified.
        root.recentProbeCache = Object.create(null)
        const history = root.readRecentHistory()
        root.recentProbeQueue = Recent.probePaths(history, root.recentDefaultPath, Qt.platform.os === "windows")
        // Project history immediately using cached/unknown state. No per-history file I/O here.
        root.projectRecentRows()
        root.startRecentProbeBatch()
    }
    // dataSources edits go through the same live ProjectDocument authority as pageManager/canvas.
    // The ordinary project Save command commits these changes to content.data.
    function saveProjectAlarmCondition(ruleId, tagName, condition, threshold, revision) {
        const ctrl = projectDocumentController
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession) return ({})
        const saved = ctrl.saveEditingAlarmCondition(ruleId, tagName, condition, threshold, revision)
        if (!saved || !saved.id) return ({})
        root.projectDirty = true
        root.refreshProjectStructure()
        root.showStatus("告警条件已应用，保存工程后写入文件")
        return saved
    }
    function createProjectDataSource() {
        const ctrl = projectDocumentController
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession) {
            root.showStatus("请先新建或打开工程")
            return ({})
        }
        const created = ctrl.addEditingDataSource(ctrl.editingRevision)
        if (!created || !created.id) {
            root.showStatus("新增数据源失败：" + (ctrl.lastError || "工程拒绝修改"))
            return ({})
        }
        root.projectDirty = true
        root.refreshProjectStructure()
        root.showStatus("已新增数据源，保存工程后写入文件")
        return created
    }
    function updateProjectDataSource(sourceId, field, value) {
        const ctrl = projectDocumentController
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession) return false
        if (!ctrl.updateEditingDataSource(sourceId, field, value, ctrl.editingRevision)) {
            root.showStatus("数据源修改失败：" + (ctrl.lastError || "工程拒绝修改"))
            return false
        }
        root.projectDirty = true
        root.refreshProjectStructure()
        root.showStatus("数据源定义已修改，保存工程后写入文件")
        return true
    }
    function deleteProjectDataSource(sourceId) {
        const ctrl = projectDocumentController
        if (!root.projectReady || !ctrl || !ctrl.hasEditingSession) return false
        if (!ctrl.removeEditingDataSource(sourceId, ctrl.editingRevision)) {
            root.showStatus("删除数据源失败：" + (ctrl.lastError || "工程拒绝修改"))
            return false
        }
        root.projectDirty = true
        root.refreshProjectStructure()
        root.showStatus("数据源定义已删除，保存工程后生效")
        return true
    }
    // #1177 包 C：从唯一权威控制器载入当前工程的真实画面与数据源，供 projectStructure/dataSources 绑定（不缓存假事实）。
    function refreshProjectStructure() {
        let pages = []
        let ds = []
        let elementCount = 0
        let entryId = ""
        let entryTitle = ""
        let authorityTags = null
        if (projectDocumentController && root.currentProjectFilePath) {
            try {
                // Read live page/data projections from the editing authority.
                // Re-reading disk here may show stale pages and reload user
                // component definitions while the current project is dirty.
                const editing = projectDocumentController.hasEditingSession
                    ? projectDocumentController.editingDocument : null
                const curId = (root.currentProject || {}).projectId || ""
                const sameProject = editing && editing.project
                    && String(editing.project.projectId || "") === String(curId)
                // beginEditing emits synchronously before _doOpen publishes the
                // new shell identity/path. Do not reload the previous project
                // during that transition: loadProject mutates the component
                // catalog. _doOpen refreshes explicitly after publishing both.
                if (editing && editing.project && !sameProject) return
                const doc = sameProject ? editing
                    : projectDocumentController.loadProject(root.currentProjectFilePath)
                if (doc && doc.project) {
                    const ps = doc.project.pages
                    if (ps && typeof ps.length === "number") {
                        for (let i = 0; i < ps.length; ++i) {
                            const pg = ps[i] || {}
                            const pid = pg.id || ("page-" + i)
                            const ptitle = pg.pageName || pg.name || pg.title || ("页面 " + (i + 1))
                            pages.push({ id: pid, label: ptitle })
                            // 全工程图元总数来自权威每页 items，不取最后访问的画布快照。
                            const items = pg.items
                            if (items && typeof items.length === "number") elementCount += items.length
                        }
                    }
                    entryId = String(doc.project.entryPageId || "")
                    for (let i = 0; i < pages.length; ++i) {
                        if (pages[i].id === entryId) { entryTitle = pages[i].label; break }
                    }
                    const dsrc = doc.project.dataSources
                    if (dsrc && typeof dsrc.length === "number") ds = dsrc
                    // 仅当权威来自同一工程的编辑会话时刷新 tag：资源树/P14/普通绑定
                    // 选择器都读 root.projectTags，复用新点位无需保存重开即可出现。
                    const tsrc = doc.project.tags
                    if (sameProject)
                        authorityTags = root.asNativeArray(tsrc)
                }
            } catch (e) { /* 只读投影，失败不阻断其它页面 */ }
        }
        // 四类工业业务对象：Shell 唯一资源树的权威投影，模型页不再自建嵌套导航。
        const objs = []
        const ctrl = projectDocumentController
        if (ctrl && root.projectReady) {
            const lists = [
                ["industrialObjectType", typeof ctrl.editingObjectTypes === "function" ? ctrl.editingObjectTypes() : []],
                ["industrialObject", typeof ctrl.editingObjectInstances === "function" ? ctrl.editingObjectInstances() : []],
                ["industrialAppDefinition", typeof ctrl.editingApplicationDefinitions === "function" ? ctrl.editingApplicationDefinitions() : []],
                ["industrialApp", typeof ctrl.editingApplicationInstances === "function" ? ctrl.editingApplicationInstances() : []]
            ]
            for (const entry of lists) {
                for (const x of (entry[1] || []))
                    objs.push({ id: x.id || "", category: entry[0],
                                label: x.name || x.id || "" })
            }
        }
        if (authorityTags !== null) root.projectTags = authorityTags
        root.modelObjects = objs
        root.realProjectPages = pages
        root.realDataSources = ds
        root.overviewPageCount = pages.length
        root.overviewElementCount = elementCount
        root.overviewEntryPageId = entryId
        root.overviewEntryPageTitle = entryTitle
    }
    // #1177 U4：清晰标识的隔离模拟预览（Prototype/Mock 边界）。
    // 原型默认运行在隔离模拟预览下：画布值由纯函数 mock 驱动，零依赖真实 Tag/RTDB，
    // 故障可定位、可独立预览；角标明确标注当前为模拟还是真实接入，避免把原型误当真实运行。
    property bool simulationPreviewEnabled: true
    readonly property string runMode: root.simulationPreviewEnabled ? "prototype-mock" : "real"
    // 隔离的模拟数据源：仅依据 objectId/type 生成确定性演示值，绝不触碰 canonical Tag 层。
    function simulateValue(objectId, type) {
        if (!objectId) return ""
        let h = 0
        const s = String(objectId)
        for (let i = 0; i < s.length; i++) h = (h * 31 + s.charCodeAt(i)) >>> 0
        const n = h % 100
        if (type === "Trend" || type === "Chart") return "历史点 " + n
        if (type === "Gauge" || type === "Indicator") return (10 + n).toFixed(1) + " %"
        if (type === "Button" || type === "Switch") return (n % 2 === 0) ? "运行" : "停止"
        return "模拟 " + n
    }
    // #1177 U5：发布真实/模拟边界（#2908 U 序列收尾）——明确哪些能力已接真实子系统、哪些是原型 mock，
    // 作为可交付演示的边界证据。现场连接必须经过正式发布和环境授权，不能由模拟预览升级代替。
    readonly property var publishBoundary: ({
        real: [
            "创建、打开及保存本地工程",
            "画面与组件属性可保存至工程文件，重开后继续编辑",
            "可在工程中配置画面组件和点位绑定"
        ],
        mock: [
            "画面预览中的数值属于模拟数据，不代表现场采集",
            "现场连接、数据质量及正式运行需要独立授权与验证"
        ],
        note: "设计器中的编辑和模拟预览不等于正式发布。现场运行须经过工程发布、运行包核验与环境授权。"
    })
    property string selectedProblemId: ""
    property var lastPageByWorkspace: ({ "project": "welcome" })
    // 跨页返回记住每页最后活动的对象会话，避免页签与编辑对象错配。
    property var lastSessionByPage: ({})
    property var openTabs: ["welcome"]
    // 页签身份统一来自工程事实：同一 pageId 下若有对象会话，只显示对象会话，不再并列两套页签。
    property var objectTabs: []
    // 唯一活动编辑会话身份：集合页 "page|<pageId>" 或对象页签 key。
    property string activeSessionKey: "page|welcome"
    readonly property var editorSessions: {
        const sessions = []
        const objects = root.objectTabs || []
        const pages = root.openTabs || []
        for (let i = 0; i < pages.length; ++i) {
            const pageId = String(pages[i])
            let objectCount = 0
            for (let j = 0; j < objects.length; ++j) {
                if (String(objects[j].pageId || "") === pageId) {
                    sessions.push({
                        key: String(objects[j].key || ""), type: "object", pageId: pageId,
                        kind: String(objects[j].kind || ""), objectId: String(objects[j].objectId || ""),
                        parentId: String(objects[j].parentId || ""), title: String(objects[j].title || ""),
                        projectId: String(objects[j].projectId || ""),
                        revision: Number(objects[j].revision !== undefined ? objects[j].revision : -1)
                    })
                    ++objectCount
                }
            }
            if (objectCount === 0)
                sessions.push({ key: "page|" + pageId, type: "page", pageId: pageId,
                                title: root.editorTabTitle(pageId) })
        }
        return sessions
    }
    // 工作台不变量：同一 pageId 不得同时出现集合页签与对象页签。
    readonly property int duplicateEditorSessionCount: {
        const sessions = root.editorSessions || []
        let count = 0
        for (let i = 0; i < sessions.length; ++i) {
            if (sessions[i].type !== "page") continue
            for (let j = 0; j < sessions.length; ++j) {
                if (sessions[j].type === "object" && sessions[j].pageId === sessions[i].pageId) {
                    ++count
                    break
                }
            }
        }
        return count
    }
    function currentEditingRevision() {
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        return (ctrl && typeof ctrl.editingRevision === "number") ? ctrl.editingRevision : -1
    }
    function objectTabKey(kind, objectId, pageId, parentId) {
        const pid = (root.currentProject && root.currentProject.projectId)
            ? String(root.currentProject.projectId) : ""
        return pid + "|" + String(kind || "") + "|" + String(objectId || "")
            + "|" + String(parentId || "") + "|" + String(pageId || "")
    }
    function sessionByKey(key) {
        const sessions = root.editorSessions || []
        for (let i = 0; i < sessions.length; ++i) {
            if (sessions[i].key === key) return sessions[i]
        }
        return null
    }
    function activateEditorSession(key) {
        const session = root.sessionByKey(String(key || ""))
        if (!session) return false
        if (session.type === "page") return root.activatePage(String(session.pageId || ""))
        return root.activateObjectTab(session.kind, session.objectId, session.pageId,
                                      session.title, session.parentId)
    }
    function matchesTypedSelection(candidate, selection) {
        const s = selection || {}
        const c = candidate || {}
        if (String(s.projectId || "") !== String(c.projectId || "")) return false
        if (String(s.resourceKind || "") !== String(c.kind || "")) return false
        if (String(s.resourceId || "") !== String(c.objectId || "")) return false
        if (String(s.parentId || "") !== String(c.parentId || "")) return false
        const sr = Number(s.revision), cr = Number(c.revision)
        if (!isNaN(sr) && !isNaN(cr) && sr >= 0 && cr >= 0 && sr !== cr) return false
        return true
    }

    readonly property var activeEditorSession: root.sessionByKey(root.activeSessionKey) || ({})
    // 活动身份必须落在可见会话集合内，否则就是无编辑器的幽灵页签。
    readonly property bool activeSessionVisible: root.sessionByKey(root.activeSessionKey) !== null
    // 页签高亮的对象必须与当前类型化选择、页面选中对象同一身份。
    readonly property bool activeSessionMatchesSelection: {
        const session = root.sessionByKey(root.activeSessionKey)
        if (!session || session.type !== "object") return true
        return root.matchesTypedSelection(session, root.typedSelection)
    }
    function palettePreviewUri(id) {
        const equipment = "qrc:/assets/primitives/devices/fluid/"
        const thumbnails = "qrc:/assets/primitives/industrial-assets/thumbnails/"
        switch (String(id || "")) {
        case "component.industrial.pump": return equipment + "device-pump-industrial.svg"
        case "component.industrial.tank": return equipment + "device-tank-neutral.svg"
        case "component.industrial.valve": return equipment + "device-valve-industrial-neutral-candidate.svg"
        case "component.industrial.pipe": return thumbnails + "pipe.svg"
        case "component.industrial.metric-card": return thumbnails + "metric-card.svg"
        case "component.industrial.metric-readout": return thumbnails + "metric-readout.svg"
        case "component.industrial.state-badge": return thumbnails + "state-badge.svg"
        case "component.industrial.labeled-value": return thumbnails + "labeled-value.svg"
        case "component.industrial.status-light": return thumbnails + "status-light.svg"
        default: return ""
        }
    }
    // 可插入资产：从 Controller 只读目录实时派生，不缓存第二份资产事实。
    readonly property var insertableAssets: {
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        if (!ctrl || !root.projectReady || typeof ctrl.assetCatalog !== "function") return []
        const catalog = ctrl.assetCatalog()
        const components = (catalog && catalog.components) ? catalog.components : []
        const result = []
        for (let i = 0; i < components.length; ++i) {
            const c = components[i] || {}
            const id = String(c.id || "")
            const modern = ModernPresentation.identity(c.type, id)
            if (modern && !ModernPresentation.definitionMatches(modern, c)) continue
            if (id.length > 0) result.push({ id: id, label: String(c.name || c.label || id),
                                            secondaryLabel: modern ? modern.englishName : "",
                                            previewUri: root.palettePreviewUri(id) })
        }
        return result
    }
    // 页签横向溢出时，把当前活动会话滚入可视区；不修改任何工程状态或会话身份。
    function ensureActiveTabVisible(flick, row) {
        if (!flick || !row) return
        const key = root.activeSessionKey
        const sessions = root.editorSessions || []
        let activeIndex = -1
        for (let i = 0; i < sessions.length; ++i)
            if (sessions[i] && sessions[i].key === key) { activeIndex = i; break }
        if (activeIndex < 0) return
        const tab = editorTabsRepeater.itemAt(activeIndex)
        if (!tab) return
        root.scrollEditorTabIntoView(tab, flick)
    }
    function scrollEditorTabIntoView(tab, flick) {
        if (!tab || !flick || flick.width <= 0) return
        const left = tab.x, right = left + tab.width
        let next = flick.contentX
        // A long tab must show at least its right-hand close control.
        if (tab.width > flick.width || right > next + flick.width) next = right - flick.width
        else if (left < next) next = left
        flick.contentX = Math.max(0, Math.min(next, Math.max(0, flick.contentWidth - flick.width)))
    }
    // Navigation history is not a document list. Retain one current collection
    // view, the project home, the open drawing, and explicit object sessions.
    function pruneNavigationTabs(current) {
        const retained = (root.openTabs || []).filter(function (p) {
            return p === current || p === "projectOverview" || p === root.canvasPageKey
                || root.objectTabs.some(function (tab) { return tab.pageId === p })
        })
        if (current && retained.indexOf(current) < 0) retained.push(current)
        root.openTabs = retained
    }
    function closeEditorSession(key) {
        const session = root.sessionByKey(key)
        if (!session) return false
        if (session.type === "object") return root.closeObjectTab(key)
        const pageId = session.pageId
        if (pageId === "welcome" || pageId === "projectOverview") return false
        const closingActive = root.activeSessionKey === key
        const sessions = root.editorSessions || []
        const index = sessions.findIndex(function (item) { return item.key === key })
        const next = sessions[index + 1] || sessions[index - 1]
        root.openTabs = root.openTabs.filter(function (p) { return p !== pageId })
        if (closingActive) {
            if (next && root.activateEditorSession(next.key)) return true
            return root.activatePage(root.projectReady ? "projectOverview" : "welcome")
        }
        return true
    }
    function closeObjectTab(key) {
        const tabs = root.objectTabs.slice()
        let idx = -1
        for (let i = 0; i < tabs.length; ++i) {
            if (tabs[i].key === key) { idx = i; break }
        }
        if (idx < 0) return false
        const closingActive = (root.activeSessionKey === key)
        const pageId = String(tabs[idx].pageId || "")
        tabs.splice(idx, 1)
        root.objectTabs = tabs
        if (!closingActive) {
            root.pruneNavigationTabs(root.activePageId)
            return true
        }
        // 关闭当前会话必须留下唯一后继：同页下一对象 → 相邻对象 → 回集合页。
        let successor = null
        for (let i = idx; i < tabs.length; ++i) {
            if (String(tabs[i].pageId || "") === pageId) { successor = tabs[i]; break }
        }
        if (!successor) successor = tabs[idx] || tabs[idx - 1]
        if (!(successor && root.activateEditorSession(successor.key))) {
            root.activeSessionKey = "page|" + pageId
            root.clearTypedSelection()
            root.clearPageObjectSelection(pageId)
        }
        root.pruneNavigationTabs(root.activePageId)
        return true
    }
    function closeEditorTabAndRestoreFocus(key) {
        if (!root.closeEditorSession(key)) return
        Qt.callLater(function () {
            const sessions = root.editorSessions || []
            for (let i = 0; i < sessions.length; ++i) {
                if (sessions[i].key !== root.activeSessionKey) continue
                const item = editorTabsRepeater.itemAt(i)
                if (item) { item.titleFocus.forceActiveFocus(Qt.TabFocusReason); return }
            }
            // If no tab survives, keep a predictable keyboard entry into content.
            pageHost.forceActiveFocus(Qt.TabFocusReason)
        })
    }
    // 回到集合页时清掉页面内部残留的对象选择，不让幽灵选中态延续。
    function clearPageObjectSelection(pageId) {
        Qt.callLater(function () {
            const item = pageHost.item
            if (!item || root.activePageId !== pageId || root.activeSessionKey !== "page|" + pageId) return
            if ("selectedObjectId" in item) item.selectedObjectId = ""
            if ("selectedApplicationId" in item) item.selectedApplicationId = ""
            if ("selectedId" in item) item.selectedId = ""
            if (typeof item.focusPoint === "function") item.focusPoint("")
        })
    }
    // 页签激活后把选择恢复到页面内部；异步回调必须校验会话身份，不得覆盖后来的导航。
    function restoreObjectSelectionInPage(kind, objectId, pageId, expectedKey, parentId, focusOnly) {
        Qt.callLater(function () {
            const item = pageHost.item
            if (!item || root.activePageId !== pageId) return
            if (expectedKey && root.activeSessionKey !== expectedKey) return
            const id = String(objectId || "")
            const parent = String(parentId || "")
            if (kind === "industrialObjectType" || kind === "industrialAppDefinition") {
                if (typeof item.selectType === "function") item.selectType(id)
                else if ("selectedId" in item) item.selectedId = id
            } else if (kind === "industrialObject") {
                if ("selectedObjectId" in item) item.selectedObjectId = id
            } else if (kind === "industrialApp") {
                if ("selectedApplicationId" in item) item.selectedApplicationId = id
            } else if (kind === "screen" || kind === "page") {
                if (typeof item.selectOnly === "function") item.selectOnly(id)
                else if ("selectedId" in item) item.selectedId = id
                root.activeScreenId = id
            } else if (kind === "dataSource" || kind === "point" || kind === "connection") {
                if (kind === "dataSource" && "selectedId" in item) item.selectedId = id
                if (kind === "point" && typeof item.focusPoint === "function") item.focusPoint(id)
                if (kind === "connection" && typeof item.focusConnection === "function") {
                    const session = root.objectTabs.find(function(t) { return t.key === expectedKey })
                    item.focusConnection(id, parent || root.selectedObjectId,
                                         !!focusOnly || !!(session && session.focusOnly))
                }
            }
        })
    }
    // Connection session identity remains the exact project/connection/parent key.
    // The user-facing title is only a current-authority projection, never a UUID
    // or a second source of identity (including for an unresolved connection).
    function connectionTabTitle(connectionId, parentId) {
        const ctrl = projectDocumentController
        if (!ctrl || !root.projectReady) return "成员连接未解析"
        const connections = (ctrl.editingMeasurementConnections() || []).filter(function (c) {
            return String(c.id || "") === String(connectionId || "")
        })
        if (connections.length !== 1) return "成员连接未解析"
        const connection = connections[0]
        const target = connection.target || {}
        const oid = String(target.objectInstanceId || "")
        if (!oid || (parentId && String(parentId) !== oid)) return "成员连接未解析"
        const objects = (ctrl.editingObjectInstances() || []).filter(function (o) { return o.id === oid })
        const object = objects.length === 1 ? objects[0] : null
        const ref = (object || {}).typeRef || {}
        const types = (ctrl.editingObjectTypes() || []).filter(function (t) {
            return t.id === ref.id && t.version === ref.version
        })
        const members = types.length === 1 ? (types[0].members || []).filter(function (m) {
            return m.id === target.memberId
        }) : []
        const member = members.length === 1 ? members[0] : null
        const project = (ctrl.editingDocument || {}).project || {}
        const pointId = (connection.source || {}).pointId
        const points = (project.tags || []).filter(function (t) { return !!pointId && t.id === pointId })
        const pointName = points.length === 1 ? String(points[0].name || "") : ""
        return String((object || {}).name || "对象未解析") + " · "
            + String((member || {}).name || "成员未解析") + (pointName ? " · " + pointName : "")
    }
    // Preserve the five-argument QML meta-object contract for C++ callers.
    function activateObjectTab(kind, objectId, pageId, title, parentId) {
        return root.activateObjectTabWithFocus(kind, objectId, pageId, title, parentId, false)
    }
    function activateObjectTabWithFocus(kind, objectId, pageId, title, parentId, focusOnly) {
        const normalizedPage = Intents.normalizePageId(pageId)
        if (!pageById(normalizedPage)) return false
        const key = root.objectTabKey(kind, objectId, normalizedPage, parentId)
        const tabs = root.objectTabs.slice()
        const label = kind === "connection" ? root.connectionTabTitle(objectId, parentId)
            : String(title || objectId || "对象")
        let found = -1
        for (let i = 0; i < tabs.length; ++i) {
            if (tabs[i].key === key) { found = i; break }
        }
        const alreadyActive = found >= 0 && root.activeSessionKey === key
            && root.activePageId === normalizedPage
        if (found >= 0) {
            // key 已由 project/kind/id/parent/page 构成稳定身份；同 key 重新激活只刷新
            // 展示名与当前修订，不把旧对象重绑到新身份。修订仍由 Controller 独立校验。
            tabs[found] = Object.assign({}, tabs[found], {
                title: label,
                projectId: String((root.currentProject || {}).projectId || ""),
                revision: root.currentEditingRevision(),
                focusOnly: !!focusOnly
            })
        }
        if (found < 0)
            tabs.push({ key: key, kind: String(kind || ""), objectId: String(objectId || ""),
                        parentId: String(parentId || ""), pageId: normalizedPage, title: label,
                        projectId: String((root.currentProject || {}).projectId || ""),
                        revision: root.currentEditingRevision(), focusOnly: !!focusOnly })
        root.objectTabs = tabs
        root.activeSessionKey = key
        // 同 key 且同页且已活动时只跳过重复页面切换，仍写类型化选择并恢复页内选择。
        const ok = alreadyActive || root.activatePageWithSession(normalizedPage, "object")
        if (!ok) {
            root.activeSessionKey = "page|" + root.activePageId
            root.objectTabs = tabs.filter(function (t) { return t.key !== key })
            return false
        }
        root.setTypedSelection(kind, objectId, parentId)
        root.restoreObjectSelectionInPage(kind, objectId, normalizedPage, key, parentId, focusOnly)
        return true
    }
    function objectDisplayName(kind, objectId) {
        const ctrl = projectDocumentController
        if (!ctrl) return String(objectId || "")
        let rows = []
        if (kind === "industrialObjectType" && typeof ctrl.editingObjectTypes === "function")
            rows = ctrl.editingObjectTypes()
        else if (kind === "industrialObject" && typeof ctrl.editingObjectInstances === "function")
            rows = ctrl.editingObjectInstances()
        else if (kind === "industrialAppDefinition" && typeof ctrl.editingApplicationDefinitions === "function")
            rows = ctrl.editingApplicationDefinitions()
        else if (kind === "industrialApp" && typeof ctrl.editingApplicationInstances === "function")
            rows = ctrl.editingApplicationInstances()
        else if (kind === "dataSource")
            rows = root.realDataSources || []
        else if (kind === "point")
            rows = root.projectTags || []
        else if (kind === "screen" || kind === "page")
            rows = root.realProjectPages || []
        for (let i = 0; i < rows.length; ++i) {
            const row = rows[i] || {}
            if (String(row.id || "") === String(objectId || ""))
                return String(row.name || row.label || row.title || objectId)
        }
        return String(objectId || "")
    }
    function editorTabTitle(pageId) {
        // 页签按对象命名（审计报告 P1-2）：画布页显示当前画面对象名，
        // 工作区页保留页面名（它们本身就是一个工具，不是对象编辑器）。
        if (pageId === "canvas" && root.activeScreenId)
            return objectDisplayName("screen", root.activeScreenId)
        const page = root.pageById(pageId)
        return page ? String(page.title || pageId) : String(pageId || "")
    }
    // #1177 G2：问题/输出面板默认收起（32px 工具条），有校验问题或用户展开时才展开，不再恒显示占屏。
    property bool problemsVisible: false

    readonly property var workspaceCatalog: [
        {
            id: "project",
            label: "项目",
            shortLabel: "项",
            pages: [
                { id: "welcome", title: "启动与项目选择", state: "empty", maturity: "real" },
                { id: "projectNew", title: "新建工程向导", state: "blocked", maturity: "prototype" },
                { id: "projectImport", title: "工程导入与迁移", state: "blocked", maturity: "prototype" },
                { id: "projectOverview", title: "项目驾驶舱", state: "empty", maturity: "real" },
                { id: "projectStructure", title: "工程结构与导航配置", state: "blocked", maturity: "prototype" },
                { id: "projectSettings", title: "项目设置", state: "read-only", maturity: "prototype" }
            ]
        },
        {
            id: "model",
            label: "模型",
            shortLabel: "模",
            pages: [
                { id: "modelBrowser", title: "模型浏览器", state: "active", maturity: "real" },
                { id: "modelDefinition", title: "模型定义编辑器", state: "active", maturity: "real" },
                { id: "modelInstances", title: "模型实例配置", state: "active", maturity: "real" }
            ]
        },
        {
            id: "screen",
            label: "画面",
            shortLabel: "画",
            pages: [
                { id: "pageManager", title: "页面管理", state: "empty", maturity: "prototype" },
                { id: "canvas", title: "画面画布编辑器", state: "active", maturity: "real" },
                { id: "library", title: "组件与图元资产浏览", state: "active", maturity: "real" }
            ]
        },
        {
            id: "data",
            label: "数据",
            shortLabel: "数",
            pages: [
                { id: "dataSources", title: "数据源管理", state: "blocked", maturity: "prototype" },
                { id: "tags", title: "Tag 与点位映射", state: "blocked", maturity: "prototype" }
            ]
        },
        {
            id: "logic",
            label: "逻辑",
            shortLabel: "逻",
            pages: [
                { id: "bindings", title: "Binding 编辑器", state: "active", maturity: "real" },
                { id: "actionEditor", title: "逻辑与动作编辑器", state: "active", maturity: "prototype" }
            ]
        },
        {
            id: "run",
            label: "运行配置",
            shortLabel: "运",
            pages: [
                { id: "alarmRules", title: "告警规则编辑器", state: "active", maturity: "prototype" },
                { id: "historyTrend", title: "历史策略与趋势编辑器", state: "blocked", maturity: "prototype" },
                { id: "validation", title: "校验与问题中心", state: "empty", maturity: "real" },
                { id: "preview", title: "预览与仿真", state: "disabled", maturity: "prototype" },
                { id: "diagnostics", title: "在线诊断", state: "read-only", maturity: "prototype" }
            ]
        },
        {
            id: "publish",
            label: "发布",
            shortLabel: "发",
            pages: [
                { id: "deployTarget", title: "部署目标与发布配置", state: "blocked", maturity: "prototype" },
                { id: "publish", title: "构建、发布与证据", state: "active", maturity: "real" }
            ]
        }
    ]

    readonly property var activeWorkspace: workspaceById(activeWorkspaceId)
    readonly property var activePages: activeWorkspace ? activeWorkspace.pages : []
    readonly property var activePage: pageById(activePageId)

    function workspaceById(workspaceId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            if (workspaceCatalog[i].id === workspaceId)
                return workspaceCatalog[i]
        }
        return null
    }

    function pageById(pageId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j) {
                if (pages[j].id === pageId)
                    return pages[j]
            }
        }
        return null
    }

    function workspaceIdForPage(pageId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j) {
                if (pages[j].id === pageId)
                    return workspaceCatalog[i].id
            }
        }
        return ""
    }

    function workspaceIds() {
        const ids = []
        for (let i = 0; i < workspaceCatalog.length; ++i)
            ids.push(workspaceCatalog[i].id)
        return ids
    }

    function pageIds() {
        const ids = []
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j)
                ids.push(pages[j].id)
        }
        return ids
    }

    function activateWorkspace(workspaceId) {
        const workspace = workspaceById(workspaceId)
        if (!workspace)
            return false

        const nextLastPages = Object.assign({}, lastPageByWorkspace)
        nextLastPages[activeWorkspaceId] = activePageId
        const rememberedPage = nextLastPages[workspaceId]
        activeWorkspaceId = workspaceId
        lastPageByWorkspace = nextLastPages
        return activatePage(rememberedPage || workspace.pages[0].id)
    }

    // 外部旧值（CLI --open-page / 历史设置）唯一归一化入口的代理：
    // C++ 截图断言需要同样的语义键，但不复制别名表——统一走 DesignerIntents.js。
    function normalizePageId(value) { return Intents.normalizePageId(value) }

    function activatePage(pageId) { return root.activatePageWithSession(pageId, "") }
    function activatePageWithSession(pageId, sessionReason) {
        // 唯一外部旧值入口：CLI --open-page / 历史设置可能传原型编号；
        // 在此单点归一化为语义键，业务层与写入路径永不接触旧编号。
        pageId = Intents.normalizePageId(pageId)
        const page = pageById(pageId)
        if (!page)
            return false
        const asObject = String(sessionReason || "") === "object"
        const asCollection = String(sessionReason || "") === "collection"

        if (activePageId === "bindings" || pageId === "bindings"
                || activePageId === "tags" || pageId === "tags") {
            root.bindingEditorContext = null
            if (pageId === "bindings" || pageId === "tags") root.clearBindingSelectionProjection()
        }

        if (activePageId === root.canvasPageKey)
            root.captureCanvasViewState()

        const workspaceId = workspaceIdForPage(pageId)
        const nextLastPages = Object.assign({}, lastPageByWorkspace)
        const nextLastSessions = Object.assign({}, lastSessionByPage)
        if (activePageId.length > 0 && activePageId !== pageId) {
            const leaving = root.sessionByKey(root.activeSessionKey)
            if (leaving && leaving.type === "object")
                nextLastSessions[activePageId] = leaving.key
        }

        // 页签路由可直接跳到其它工作区的页面。跳转前必须先记录被离开工作区的
        // 当前页，否则该工作区的上下文会退回到过期的历史页。
        if (activeWorkspaceId.length > 0 && activePageId.length > 0)
            nextLastPages[activeWorkspaceId] = activePageId

        if (workspaceId.length > 0)
            activeWorkspaceId = workspaceId
        activePageId = pageId

        // 活动会话必须对应可见编辑器且与当前编辑对象同一身份：
        // 先保留已激活且仍在本页的会话；否则按类型化选择定位同页会话并完整恢复对象，
        // 不让页签高亮 A、检查器与保存对象却是 B。只有本页没有对象会话才回集合页签。
        if (asCollection) {
            root.activeSessionKey = "page|" + pageId
            root.clearTypedSelection()
        } else if (!asObject) {
            const tabs = root.objectTabs || []
            let target = null
            for (let i = 0; i < tabs.length; ++i) {
                if (tabs[i].key === root.activeSessionKey && tabs[i].pageId === pageId) {
                    target = tabs[i]
                    break
                }
            }
            if (!target) {
                const selection = root.typedSelection || {}
                if (String(selection.resourceId || "").length > 0) {
                    for (let i = 0; i < tabs.length; ++i) {
                        if (tabs[i].pageId === pageId
                                && root.matchesTypedSelection(tabs[i], selection)) {
                            target = tabs[i]
                            break
                        }
                    }
                }
            }
            if (!target) {
                const remembered = String((root.lastSessionByPage || {})[pageId] || "")
                if (remembered.length > 0) {
                    for (let i = 0; i < tabs.length; ++i) {
                        if (tabs[i].key === remembered && tabs[i].pageId === pageId) {
                            target = tabs[i]
                            break
                        }
                    }
                }
            }
            if (target) {
                root.activeSessionKey = target.key
                root.setTypedSelection(target.kind, target.objectId, target.parentId)
                root.restoreObjectSelectionInPage(target.kind, target.objectId,
                                                  target.pageId, target.key, target.parentId)
            } else {
                root.activeSessionKey = "page|" + pageId
                root.clearTypedSelection()
            }
        }

        nextLastPages[activeWorkspaceId] = pageId
        lastPageByWorkspace = nextLastPages
        lastSessionByPage = nextLastSessions

        // #1177 P0-B #5：离开画布页（进入其它页）时清空载入守卫，使再次进入 canvas 时
        // 重新从 .hy 载入，避免页面切换销毁/重建画布实例后残留空画布。
        if (pageId !== root.canvasPageKey) root._canvasLoadedProjectId = ""

        // #1177 闭环：进入画布时按需从 .hy 恢复几何/绑定（仅工程身份变化时），实现重开核对。
        // 手动视口是页内临时状态：先重新投影画布，再恢复离开前保存的缩放/平移。
        if (pageId === root.canvasPageKey) {
            Qt.callLater(root.ensureCanvasLoaded)
            Qt.callLater(root.restoreCanvasViewState)
        }

        // #1177 模型创作 UI 打磨：离开 canvas 时清除跳转高亮/删除线索（进入 canvas 时保留，供画布处理）。
        if (pageId !== root.canvasPageKey) {
            selectionRetryTimer.clear()
            root.pendingHighlightType = ""
            root.pendingHighlightWidgetId = ""
            root.pendingDeleteType = ""
        }

        root.pruneNavigationTabs(pageId)
        return true
    }

    // 稳定连接定位：模型页传入对象/连接 ID，Shell 切到数据工作区并让正式编辑器选中/打开。
    // 空 connectionId 表示「为该对象新增连接」：不创建伪连接页签，只把对象身份交给编辑器。
    function locateConnectionInData(connectionId, objectId, applicationId) {
        root.selectedIndustrialObjectId = String(objectId || "")
        if (applicationId) root.selectedApplicationId = String(applicationId)
        if (connectionId)
            root.navigateTo("data.connection.locate", { objectId: connectionId, parentId: objectId })
        else
            root.navigateTo("data.connection.new", { objectId: objectId, applicationId: applicationId })
    }

    // 全局快捷键与菜单/工具栏使用同一命令入口，不新增第二套动作实现。
    Shortcut {
        sequences: [StandardKey.Save]
        enabled: root.workbench.commands.canSave
        onActivated: root.saveActivePage()
    }
    Shortcut {
        sequences: [StandardKey.New]
        onActivated: root.requestNewProject("未命名工程")
    }
    Shortcut {
        sequences: [StandardKey.Open]
        onActivated: root.requestOpenProjectFile()
    }
    // Ctrl+Tab：在已打开的页面页签间轮转；只读切换视图上下文，不改工程事实。
    Shortcut {
        sequence: "Ctrl+Tab"
        enabled: root.editorSessions.length > 1
        onActivated: {
            const sessions = root.editorSessions || []
            let idx = -1
            for (let i = 0; i < sessions.length; ++i) {
                if (sessions[i].key === root.activeSessionKey) { idx = i; break }
            }
            const next = sessions[(idx + 1) % sessions.length]
            if (next) root.activateEditorSession(next.key)
        }
    }
    // Ctrl+W uses the same close command as the independent tab button.
    Shortcut {
        sequence: "Ctrl+W"
        enabled: !!root.activeEditorSession.key
            && (root.activeEditorSession.type === "object"
                || (root.activeEditorSession.pageId !== "projectOverview"
                    && root.activeEditorSession.pageId !== "welcome"))
        onActivated: root.closeEditorTabAndRestoreFocus(root.activeEditorSession.key)
    }
    // Ctrl+K：把焦点交给资源树搜索框（命令/资源定位入口）。不新增第二工程事实源。
    property int focusResourceSearchTick: 0
    Shortcut {
        sequence: "Ctrl+K"
        onActivated: root.focusResourceSearchTick++
    }

    menuBar: MenuBar {
        objectName: "designerCommandMenu"
        Menu {
            title: "文件"
            MenuItem { text: "新建工程 (Ctrl+N)"; onTriggered: root.requestNewProject("未命名工程") }
            MenuItem { text: "打开工程 (Ctrl+O)"; onTriggered: root.requestOpenProjectFile() }
            MenuSeparator {}
            MenuItem { text: "保存 (Ctrl+S)"; enabled: root.workbench.commands.canSave; onTriggered: root.saveActivePage() }
            MenuItem { text: "另存为"; enabled: root.workbench.commands.canSaveAs; onTriggered: root.requestSaveProjectFile() }
        }
        Menu {
            title: "编辑"
            MenuItem { text: "页面管理"; enabled: root.workbench.identity.hasProject; onTriggered: root.navigateTo("screen.manage") }
            MenuItem { text: "模型定义"; enabled: root.workbench.identity.hasProject; onTriggered: root.navigateTo("model.definition") }
            MenuItem { text: "点位与绑定"; enabled: root.workbench.identity.hasProject; onTriggered: root.navigateTo("bindings") }
        }
        Menu {
            title: "视图"
            MenuItem { text: "资源面板"; checkable: true; checked: root.contextPanelExpanded; enabled: root.workbench.shell.contextPanel.visible; onTriggered: root.contextPanelExpanded = checked }
            MenuItem { text: "检查器"; checkable: true; checked: root.inspectorExpanded; enabled: root.workbench.shell.inspectorToggle.visible; onTriggered: root.inspectorExpanded = checked }
            MenuSeparator {}
            MenuItem { objectName: "themeLight"; text: "浅色"; checkable: true; checked: HyTheme.desired === "Light"; enabled: !!root.desktopAppearance; onTriggered: HyTheme.choose("Light") }
            MenuItem { objectName: "themeDark"; text: "深色"; checkable: true; checked: HyTheme.desired === "Dark"; enabled: !!root.desktopAppearance; onTriggered: HyTheme.choose("Dark") }
            MenuItem { objectName: "themeSystem"; text: "跟随系统"; checkable: true; checked: HyTheme.desired === "System"; enabled: !!root.desktopAppearance; onTriggered: HyTheme.choose("System") }
            MenuItem { text: "系统高对比已优先启用"; enabled: false; visible: HyTheme.effective === "HighContrast" }
        }
        Menu {
            title: "工程"
            MenuItem { text: "运行校验"; enabled: root.workbench.commands.canValidate; onTriggered: root.executeLifecycleAction("validation") }
            MenuItem { text: "隔离模拟预览"; enabled: root.workbench.commands.canPreview; onTriggered: root.executeLifecycleAction("preview") }
            MenuItem { text: "发布准备"; enabled: root.workbench.commands.canPublish; onTriggered: root.executeLifecycleAction("publish") }
        }
    }

    header: Rectangle {
        objectName: "appHeaderUnit"
        implicitHeight: root.compactHeader ? 84 : 48
        color: HyTokens.surfacePanel
        border.color: HyTokens.borderSubtle
        border.width: HyTokens.borderWidthDefault

        GridLayout {
            anchors.fill: parent
            anchors.margins: HyTokens.spaceSm
            columns: root.compactHeader ? 1 : 2
            columnSpacing: HyTokens.spaceLg
            rowSpacing: HyTokens.spaceXs
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: HyTokens.spaceSm

            // 工程身份是页面内唯一产品状态标识；产品品牌由系统标题栏表达，不在应用页头重复。
            Rectangle {
                objectName: "shellProjectIdentity"
                Layout.preferredHeight: 32
                Layout.minimumWidth: 112
                Layout.preferredWidth: Math.min(220, projectIdentityText.implicitWidth + 34)
                Layout.maximumWidth: 220
                radius: HyTokens.radiusSm
                color: HyTokens.surfacePanelAlt
                border.width: HyTokens.borderWidthDefault
                border.color: HyTokens.borderSubtle
                // 工程位置是环境事实：悬停显示真实 .hy 路径，让用户立即看到工程落在哪里。
                ToolTip {
                    visible: identityHover.hovered && root.currentProjectFilePath.length > 0
                    text: "工程文件：" + root.currentProjectFilePath
                    delay: 400
                }
                HoverHandler { id: identityHover }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: HyTokens.spaceSm
                    anchors.rightMargin: HyTokens.spaceSm
                    spacing: 6

                    Rectangle {
                        Layout.preferredWidth: 6
                        Layout.preferredHeight: 6
                        radius: 3
                        color: root.projectReady ? (root.projectDirty ? HyTokens.stateWarning : HyTokens.stateGood)
                                                 : HyTokens.textDisabled
                    }
                    Text {
                        id: projectIdentityText
                        Layout.fillWidth: true
                        // 全局 dirty 指示：色点 + 文本星号双编码，不只靠颜色（审计 P1-5/P2-1）。
                        text: (root.currentProject && root.currentProject.name)
                              ? (root.projectDirty ? root.currentProject.name + " *" : root.currentProject.name)
                              : "未打开工程"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeControl
                        elide: Text.ElideRight
                    }
                }
            }

                Item { Layout.fillWidth: true }
            }
            RowLayout {
                Layout.fillWidth: root.compactHeader
                Layout.fillHeight: true
                Layout.alignment: root.compactHeader ? Qt.AlignLeft : Qt.AlignRight
                spacing: root.compactHeader ? HyTokens.spaceXs : HyTokens.spaceSm

            // #1177 U4：清晰标识隔离模拟预览边界（Prototype/Mock vs Real），避免把原型误当真实运行。
            // 角标本身即开关：点击在「模拟预览」与「真实接入」间切换，并驱动画布（canvas）预览态。
            HyToolButton {
                objectName: "topbar-simulationMode"
                outlined: true
                glyphPath: "M1.5 9 H4 L6 4 L9 12 L11 7 H14.5"
                visible: root.workbench.shell.appHeader.modeBoundary.visible
                text: root.simulationPreviewEnabled ? "预览：模拟" : "预览：离线"
                checkable: false
                tooltipText: root.simulationPreviewEnabled
                    ? "当前为设计/模拟预览，无现场观测；点击切换至离线只读"
                    : "当前为离线设计预览，无现场观测；点击切换至模拟"
                Accessible.description: tooltipText
                onClicked: root.simulationPreviewEnabled = !root.simulationPreviewEnabled
            }

            // 顶栏是全局命令单元；每个按钮的可见性来自 shell 单元契约，不再按页面临时判断。
            HyToolButton {
                objectName: "topbar-new"
                outlined: true
                glyphPath: "M3 1.5 H10 L14 5.5 V14.5 H3 Z M10 1.5 V5.5 H14 M6 9 H11 M8.5 6.5 V11.5"
                text: "新建"
                visible: root.workbench.shell.appHeader.entryCommands.visible
                tooltipText: "创建新的空白工程 (Ctrl+N)"
                onClicked: root.requestNewProject("未命名工程")
            }
            HyToolButton {
                objectName: "topbar-openFile"
                outlined: true
                glyphPath: "M1.5 4 H6 L8 2.5 H14 V6 M1.5 4 V13.5 H13 L15.2 6.5 H5 L1.5 13.5"
                text: "打开"
                visible: root.workbench.shell.appHeader.entryCommands.visible
                tooltipText: "打开已有工程文件 (Ctrl+O)"
                onClicked: root.requestOpenProjectFile()
            }
            // 分隔线只在两侧命令都可见时出现；未打开工程不再留右端空分隔线。
            Rectangle {
                visible: root.workbench.shell.appHeader.projectCommands.visible
                Layout.preferredWidth: 1; Layout.preferredHeight: HyTokens.controlHeightSm; color: HyTokens.borderSubtle
            }

            HyToolButton {
                objectName: "topbar-save"
                outlined: true
                accent: root.projectDirty
                glyphPath: "M2 2 H11 L14 5 V14 H2 Z M5 2 V6 H11 V2 M5 14 V10 H11 V14"
                text: "保存"
                visible: root.workbench.shell.appHeader.projectCommands.visible
                enabled: root.workbench.commands.canSave
                tooltipText: enabled ? "保存当前工程 (Ctrl+S)" : "未打开工程，无法保存"
                onClicked: root.saveActivePage()
            }
            HyToolButton {
                objectName: "topbar-saveAs"
                outlined: true
                glyphPath: "M2 2 H11 L14 5 V10 M2 2 V14 H8 M5 2 V6 H11 V2 M9 12 H15 M12 9 V15"
                text: root.width < 1500 ? "另存" : "另存为"
                visible: root.workbench.shell.appHeader.projectCommands.visible
                enabled: root.workbench.commands.canSaveAs
                tooltipText: enabled ? "另存为可管理的工程文件 (Ctrl+Shift+S)" : "未打开工程，无法另存为"
                onClicked: root.requestSaveProjectFile()
            }
            Rectangle {
                visible: root.workbench.shell.appHeader.projectCommands.visible
                Layout.preferredWidth: 1; Layout.preferredHeight: HyTokens.controlHeightSm; color: HyTokens.borderSubtle
            }

            HyToolButton {
                objectName: "topbar-validate"
                outlined: true
                glyphPath: "M2 2 H14 V14 H2 Z M4.5 8 L7 10.5 L11.5 5.5"
                text: "校验"
                visible: root.workbench.shell.appHeader.projectCommands.visible
                enabled: root.workbench.commands.canValidate
                tooltipText: enabled ? "校验当前工程 (F7)" : "未打开工程，无法校验"
                // 就地运行校验并展开问题面板，不切离画面页：
                // 切页会重建画布，丢失尚未落盘的 Inspector 编辑。
                onClicked: root.executeLifecycleAction("validation")
            }
            HyToolButton {
                objectName: "topbar-preview"
                outlined: enabled
                glyphPath: "M4 2 L13 8 L4 14 Z"
                text: "运行预览"
                visible: root.workbench.shell.appHeader.projectCommands.visible
                enabled: root.workbench.commands.canPreview
                tooltipText: enabled ? "进入隔离模拟预览 (F5)" : ("不可预览：" + root.workbench.preview.reason)
                onClicked: root.executeLifecycleAction("preview")
            }
            HyToolButton {
                objectName: "topbar-publish"
                outlined: enabled
                glyphPath: "M8 2 V10 M4.5 5.5 L8 2 L11.5 5.5 M2 10 V14 H14 V10"
                text: root.width < 1500 ? "发布" : "发布准备"
                visible: root.workbench.shell.appHeader.projectCommands.visible
                enabled: root.workbench.commands.canPublish
                tooltipText: enabled ? "进入发布准备" : ("不可发布：" + root.workbench.publish.reason)
                onClicked: root.executeLifecycleAction("publish")
            }
                Item { Layout.fillWidth: true; visible: root.compactHeader }
            }
        }
    }

    footer: Rectangle {
        objectName: "statusBarUnit"
        implicitHeight: 28
        color: HyTokens.surfacePanel
        border.color: HyTokens.borderSubtle
        border.width: HyTokens.borderWidthDefault

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: HyTokens.spaceMd
            anchors.rightMargin: HyTokens.spaceMd
            spacing: HyTokens.spaceLg

            Text {
                text: "未连接现场"
                color: HyTokens.stateOffline
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                font.weight: HyTokens.fontWeightControl
            }

            Text {
                // 工程文件位置是环境事实，放在状态栏而非重复工程身份；完整路径见顶栏工程身份 ToolTip。
                visible: root.workbench.identity.hasProject
                text: String(root.workbench.identity.projectFileName || "")
                Layout.maximumWidth: Math.min(260, root.width * 0.22)
                color: HyTokens.textSecondary
                font.family: HyTokens.fontCodeFamily
                font.pixelSize: HyTokens.fontSizeCaption
                elide: Text.ElideMiddle
                ToolTip { visible: fileHover.hovered && root.currentProjectFilePath.length > 0; text: root.currentProjectFilePath }
                HoverHandler { id: fileHover }
            }

            Text {
                visible: root.workbench.shell.statusBar.showWorkspace
                text: root.activeWorkspace.label
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
            }

            Text {
                Layout.fillWidth: true
                // 保存/另存/绑定等动作通过 showStatus 写入 statusMessage；此前这里硬编码
                // 「工程会话已加载」，导致所有失败与成功反馈对用户都不可见。
                text: root.statusMessage.length > 0
                      ? root.statusMessage
                      : root.workbench.view.statusText
                color: root.statusMessage.length > 0 ? HyTokens.textPrimary : HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }

            Text {
                visible: root.workbench.shell.statusBar.showViewport
                text: root.width + " × " + root.height
                color: HyTokens.textSecondary
                font.family: HyTokens.fontCodeFamily
                font.pixelSize: HyTokens.fontSizeCaption
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            objectName: "workspaceNavUnit"
            visible: root.workbench.shell.workspaceNav.visible
            Layout.preferredWidth: root.activityBarWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanelAlt
            border.color: HyTokens.borderStrong
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                anchors.topMargin: HyTokens.spaceSm
                anchors.bottomMargin: HyTokens.spaceSm
                spacing: root.height < 620 ? HyTokens.spaceXs : HyTokens.spaceSm

                Repeater {
                    model: root.workspaceCatalog

                    delegate: Item {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: root.activityRowHeight
                        // 审计 P0-4：七工作区进键盘焦点链；checked 表达当前工作区（单选语义）。
                        objectName: "activity-" + modelData.id
                        activeFocusOnTab: root.workbench.shell.workspaceNav.interactive || modelData.id === "project"
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.label
                        Accessible.description: modelData.id !== "project" && !root.workbench.shell.workspaceNav.interactive
                                                ? "未打开工程，暂不可用" : modelData.label
                        Accessible.checkable: true
                        Accessible.checked: root.activeWorkspaceId === modelData.id
                        Accessible.focusable: true
                        Keys.onReturnPressed: { if (activeFocusOnTab) root.activateWorkspace(modelData.id) }
                        Keys.onSpacePressed: { if (activeFocusOnTab) root.activateWorkspace(modelData.id) }

                        Rectangle {
                            id: activityButton
                            objectName: "activitySurface-" + parent.modelData.id
                            anchors.centerIn: parent
                            width: root.activityButtonSize
                            height: root.activityRowHeight - 4
                            radius: HyTokens.radiusMd
                            color: root.activeWorkspaceId === parent.modelData.id
                                   ? HyTokens.selectionBackground
                                   : activityHover.hovered
                                     ? HyTokens.surfacePanelAlt
                                     : "transparent"
                            border.color: parent.activeFocus || root.activeWorkspaceId === parent.modelData.id
                                          ? HyTokens.brandPrimary : "transparent"
                            border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                            Rectangle {
                                anchors.left: parent.left
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                width: HyTokens.selectionBarWidth
                                color: HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                visible: root.activeWorkspaceId === activityButton.parent.modelData.id
                            }

                            // 工作区矢量图标
                            Shape {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.top: parent.top
                                anchors.topMargin: root.height < 620 ? 2 : 6
                                width: 24
                                height: 24
                                layer.enabled: true
                                layer.samples: 4
                                asynchronous: true

                                ShapePath {
                                    objectName: "activityGlyph-" + activityButton.parent.modelData.id
                                    strokeColor: root.activeWorkspaceId === activityButton.parent.modelData.id
                                                 ? HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                                 : (root.workbench.shell.workspaceNav.interactive
                                                    ? HyTokens.textSecondary : HyTokens.textDisabled)
                                    strokeWidth: 1.8
                                    fillColor: "transparent"
                                    capStyle: ShapePath.RoundCap
                                    joinStyle: ShapePath.RoundJoin
                                    startX: 0; startY: 0

                                    PathSvg {
                                        path: {
                                            const id = activityButton.parent.modelData.id
                                            switch (id) {
                                            case "project": return "M3 6 L10 6 L12 4 L21 4 L21 20 L3 20 Z"
                                            case "model":   return "M12 2 L22 8 L22 18 L12 22 L2 18 L2 8 Z M12 12 L22 8 M12 12 L2 8 M12 12 L12 22"
                                            case "screen":  return "M2 4 L22 4 L22 16 L2 16 Z M8 20 L16 20 M12 16 L12 20"
                                            case "data":    return "M5 3 L19 3 L19 6 C19 8 15 9 12 9 C9 9 5 8 5 6 Z M5 6 L5 12 C5 14 9 15 12 15 C15 15 19 14 19 12 L19 6 M5 12 L5 18 C5 20 9 21 12 21 C15 21 19 20 19 18 L19 12"
                                            case "logic":   return "M6 4 L6 9 M6 9 C6 12 18 4 18 9 C18 14 6 18 6 21 M6 9 L12 9"
                                            case "run":     return "M7 4 L19 12 L7 20 Z"
                                            case "publish": return "M12 3 L12 16 M8 8 L12 3 L16 8 M4 17 L4 20 L20 20 L20 17"
                                            default:        return ""
                                            }
                                        }
                                    }
                                }
                            }

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 3
                                objectName: "activityLabel-" + activityButton.parent.modelData.id
                                text: activityButton.parent.modelData.label
                                color: root.activeWorkspaceId === activityButton.parent.modelData.id
                                       ? HyTokens.selectedForeground(true, HyTokens.brandPrimary)
                                       : (root.workbench.shell.workspaceNav.interactive
                                          ? HyTokens.textSecondary : HyTokens.textDisabled)
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.weight: root.activeWorkspaceId === activityButton.parent.modelData.id
                                             ? Font.DemiBold : Font.Normal
                            }

                            TapHandler {
                                enabled: root.workbench.shell.workspaceNav.interactive
                                         || activityButton.parent.modelData.id === "project"
                                onTapped: root.activateWorkspace(activityButton.parent.modelData.id)
                            }

                            HoverHandler { id: activityHover }
                        }

                        ToolTip.visible: activityHover.hovered
                        ToolTip.text: modelData.id === "project" ? "项目驾驶舱（工程入口）"
                                      : (root.workbench.shell.workspaceNav.interactive
                                         ? modelData.label
                                         : modelData.label + " · 未打开工程，暂不可用")
                        ToolTip.delay: 500
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle {
            objectName: "contextPanelUnit"
            visible: root.workbench.shell.contextPanel.visible && root.effectiveContextWidth > 0
            clip: true
            Layout.preferredWidth: root.effectiveContextWidth
            Layout.minimumWidth: root.effectiveContextWidth
            Layout.maximumWidth: root.effectiveContextWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            // #1177 B｜三层导航第二层：上下文资源树（随 currentProject 变化），
            // 取代此前固定的 welcome–publish 页面功能菜单；工作区页面导航仍完整保留在树下半部。
            DesignerComponents.HyContextTree {
                workbench: root.workbench
                focusSearchTick: root.focusResourceSearchTick
            // 父级是 Rectangle（非 Layout 容器），必须 anchors 填充；
                // Layout.fillWidth/fillHeight 在这里不会生效（曾导致资源树宽度塌缩为空白）。
                anchors.fill: parent
                projectName: root.currentProject ? (root.currentProject.name || "") : ""
                projectReady: root.projectReady
                projectDirty: root.projectDirty
                validationRan: root.validationRan
                validationStale: root.validationStale
                validationErrors: root.validationErrors
                validationWarnings: root.validationWarnings
                projectPages: root.realProjectPages
                projectTags: root.projectTags
                dataSources: root.realDataSources
                modelObjects: root.modelObjects
                activeEditorSession: root.activeEditorSession
                typedSelection: root.typedSelection
                insertableAssets: root.insertableAssets
                canvasOutline: root.currentCanvasOutline()
                onCanvasOutlineActivated: function(projectId, screenId, widgetId) {
                    if (!root.selectCanvasOutlineWidget(projectId, screenId, widgetId))
                        root.showStatus("图元已失效或画面已切换，请重新选择")
                }
                workspacePages: root.activePages
                workspaceLabel: root.activeWorkspace ? root.activeWorkspace.label : ""
                workspaceId: root.activeWorkspaceId
                activePageId: root.activePageId
                selectedScreenId: root.activeScreenId
                selectedObjectId: root.selectedObjectId
                onPageActivated: function(pageId) { root.activatePage(pageId) }
                onScreenResourceActivated: function(screenId, intent) {
                    if (intent === "manage") {
                        root.activateObjectTab("screen", screenId, "pageManager",
                                               root.objectDisplayName("screen", screenId), "")
                    } else {
                        root.navigateTo("screen.canvas", { screenId: screenId })
                    }
                }
                onTagResourceActivated: function(tagName) {
                    const point = (root.projectTags || []).find(function (t) {
                        return String((t || {}).name || "") === String(tagName)
                    })
                    root.activateObjectTab("point", point ? String(point.id || tagName) : String(tagName),
                                           "tags", String(tagName), "")
                }
                onDataSourceActivated: function(sourceId) {
                    root.activateObjectTab("dataSource", sourceId, "dataSources",
                                           root.objectDisplayName("dataSource", sourceId), "")
                }
                onOverviewActivated: root.navigateTo("project.overview")
                onLifecycleActionRequested: function(action) { root.executeLifecycleAction(action) }
                onEntryModeRequested: function(mode) {
                    const welcome = pageHost ? pageHost.item : null
                    if (welcome && welcome.hasOwnProperty("entryMode")) welcome.entryMode = mode
                }
                onScreenCreateRequested: root.requestCreateScreen()
                onScreenDeleteRequested: function(pageId) { root.requestDeleteScreen(pageId) }
                onPresentationModeActivated: function (mode) {
                    root.navigateTo("component.library", { libraryMode: mode })
                }
                onAssetActivated: function (assetId) {
                    const insertedId = root.insertAssetById(assetId)
                    if (!insertedId) root.showStatus("所选资产当前不可插入")
                }
                onModelCategoryRequested: function (category, action) {
                    root.openModelCategoryWithAction(category, action)
                }
                onModelObjectActivated: function (category, objectId) {
                    // 资源点击只声明目标分区与稳定对象身份，不写全局兼容选择造成异类污染。
                    const section = root.modelSectionFor(category)
                    root.requestModelSection(section,
                        (category === "industrialObjectType" || category === "industrialObject") ? objectId : "",
                        (category === "industrialAppDefinition" || category === "industrialApp") ? objectId : "")
                    const targetPage = (category === "industrialObjectType" || category === "industrialAppDefinition")
                        ? "modelDefinition" : "modelInstances"
                    root.activateObjectTab(category, objectId, targetPage,
                                           root.objectDisplayName(category, objectId), "")
                }
            }

            MouseArea {
                objectName: "contextTreeResizeHandle"
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 6
                cursorShape: Qt.SplitHCursor
                property real dragStartX: 0
                property int dragStartWidth: 0
                // 用相对 Shell 内容项坐标而非 handle 局部 mouseX：handle 仅 4px 宽，
                // 局部坐标在鼠标移出 handle 后会钳制导致跳变/抖动。
                // root 是 ApplicationWindow（非 Item），mapToItem 必须传 QQuickItem：用 contentItem。
                function shellX() { return mapToItem(root.contentItem, mouseX, mouseY).x }
                onPressed: { dragStartX = shellX(); dragStartWidth = root.contextTreeWidth; mouse.accepted = true }
                onPositionChanged: {
                    if (!pressed) return
                    root.contextTreeWidth = Math.max(180, Math.min(360, dragStartWidth + (shellX() - dragStartX)))
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // #1177 基线对齐（HY-UX-DES-002）：恢复「活动栏 → 资源树 → 编辑器页签」第三层。
            // 页签只显示已打开页面（去重由 activatePage 负责）；非 real 页在右侧给出成熟度徽标，
            // 避免把交互原型或占位页当成已完成能力。
            Rectangle {
                objectName: "editorTabBar"
                visible: root.workbench.shell.editorTabs.visible
                Layout.fillWidth: true
                implicitHeight: root.workbench.shell.editorTabs.visible ? 38 : 0
                color: HyTokens.surfacePanel
                border.width: root.workbench.shell.editorTabs.visible ? 1 : 0
                border.color: HyTokens.borderSubtle
                clip: true

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 4

                    // 页签区可横向滚动，与右侧固定动作区分开；长标题省略+完整提示，
                    // 活动页签切换时滚入可视区，溢出时仍可鼠标访问全部会话。
                    Flickable {
                        id: editorTabsFlick
                        objectName: "editorTabsViewport"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        flickableDirection: Flickable.HorizontalFlick
                        boundsBehavior: Flickable.StopAtBounds
                        contentWidth: editorTabsRow.implicitWidth
                        contentHeight: height

                        RowLayout {
                            id: editorTabsRow
                            height: parent.height
                            spacing: 4

                            Repeater {
                                id: editorTabsRepeater
                                model: root.editorSessions
                                delegate: Rectangle {
                                    id: editorSessionTab
                                    required property var modelData
                                    required property int index
                                    readonly property bool isActiveTab: root.activeSessionKey === modelData.key
                                    readonly property bool isObjectTab: modelData.type === "object"
                                    readonly property bool closable: isObjectTab
                                        || (modelData.pageId !== "projectOverview" && modelData.pageId !== "welcome")
                                    property alias titleFocus: tabTitle
                                    Layout.preferredHeight: Math.max(32, HyTokens.fontSizeControl + 16)
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.maximumWidth: 240
                                    Layout.preferredWidth: Math.min(240, tabText.implicitWidth + (closable ? 48 : 24))
                                    radius: HyTokens.radiusSm
                                    color: isActiveTab ? HyTokens.surfaceElevated : "transparent"
                                    border.width: isActiveTab ? 1 : 0
                                    border.color: HyTokens.borderSubtle
                                    function showFocusedTab() {
                                        root.scrollEditorTabIntoView(editorSessionTab, editorTabsFlick)
                                    }
                                    function activateSession() {
                                        if (isObjectTab) root.activateObjectTab(modelData.kind, modelData.objectId, modelData.pageId, modelData.title, modelData.parentId)
                                        else root.activatePage(modelData.pageId)
                                    }
                                    Rectangle {
                                        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                        height: HyTokens.selectionBarThickness; color: HyTokens.brandPrimary
                                        visible: editorSessionTab.isActiveTab
                                    }
                                    Item {
                                        id: tabTitle
                                        objectName: "editorTabTitle-" + editorSessionTab.modelData.key
                                        anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
                                        anchors.right: editorSessionTab.closable ? tabClose.left : parent.right
                                        activeFocusOnTab: true
                                        Accessible.role: Accessible.PageTab
                                        Accessible.name: editorSessionTab.modelData.title
                                        Accessible.selected: editorSessionTab.isActiveTab
                                        Accessible.onPressAction: editorSessionTab.activateSession()
                                        onActiveFocusChanged: if (activeFocus) editorSessionTab.showFocusedTab()
                                        Rectangle { anchors.fill: parent; anchors.margins: 1; color: "transparent"; border.width: tabTitle.activeFocus ? HyTokens.focusRingWidth : 0; border.color: HyTokens.focusRingColor; radius: HyTokens.radiusSm }
                                        Text {
                                            id: tabText
                                            anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                            anchors.margins: HyTokens.spaceSm
                                            text: editorSessionTab.modelData.title
                                            color: editorSessionTab.isActiveTab ? HyTokens.textPrimary : HyTokens.textSecondary
                                            font.pixelSize: HyTokens.fontSizeControl; font.family: HyTokens.fontFamily
                                            elide: Text.ElideRight
                                        }
                                        TapHandler { onTapped: { tabTitle.forceActiveFocus(Qt.MouseFocusReason); editorSessionTab.activateSession() } }
                                        Keys.onReturnPressed: event => { event.accepted = true; editorSessionTab.activateSession() }
                                        Keys.onSpacePressed: event => { event.accepted = true; if (!event.isAutoRepeat) editorSessionTab.activateSession() }
                                        HoverHandler { id: editorTabHover }
                                        ToolTip { visible: editorTabHover.hovered; text: editorSessionTab.modelData.title; delay: 500 }
                                    }
                                    HyToolButton {
                                        id: tabClose
                                        objectName: "editorTabClose-" + editorSessionTab.modelData.key
                                        // Some Qt software Shape renderers do not clip a vector
                                        // glyph against the Flickable. Do not render an offscreen
                                        // close control; title focus first scrolls it into view.
                                        visible: editorSessionTab.closable
                                            && editorSessionTab.x + x >= editorTabsFlick.contentX - 0.5
                                            && editorSessionTab.x + x + width <= editorTabsFlick.contentX + editorTabsFlick.width + 0.5
                                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                        anchors.rightMargin: 2; width: 26; height: 26
                                        glyphPath: "M4 4 L12 12 M12 4 L4 12"
                                        tooltipText: "关闭 " + editorSessionTab.modelData.title
                                        Accessible.name: tooltipText
                                        onActiveFocusChanged: if (activeFocus) editorSessionTab.showFocusedTab()
                                        onClicked: root.closeEditorTabAndRestoreFocus(editorSessionTab.modelData.key)
                                    }
                                }
                            }
                        }
                        // Wait for the Repeater/Layout geometry to settle before scrolling.
                        function revealActive() { root.ensureActiveTabVisible(editorTabsFlick, editorTabsRow) }
                        onContentWidthChanged: Qt.callLater(revealActive)
                        onWidthChanged: Qt.callLater(revealActive)
                        Connections {
                            target: root
                            function onActiveSessionKeyChanged() { Qt.callLater(editorTabsFlick.revealActive) }
                        }
                    }

                    // 固定动作区不随页签滚动；窄屏下仍可达。
                    HyToolButton {
                        objectName: "toggleResourcePanel"
                        outlined: true
                        visible: root.workbench.shell.contextPanel.visible
                        text: root.width < 1000 ? "资源" : (root.effectiveContextWidth > 0 ? "隐藏资源" : "显示资源")
                        tooltipText: root.effectiveContextWidth > 0 ? "隐藏资源树" : "显示资源树"
                        checkable: false
                        onClicked: {
                            if (root.effectiveContextWidth > 0) root.contextPanelExpanded = false
                            else {
                                root.contextPanelExpanded = true
                                if (root.sideBudget < 460) root.inspectorExpanded = false
                            }
                        }
                    }
                    HyToolButton {
                        objectName: "toggleContextInspector"
                        outlined: true
                        visible: root.workbench.shell.inspectorToggle.visible
                        text: root.width < 1000 ? "属性" : (root.inspectorExpanded ? "隐藏检查器" : "显示检查器")
                        tooltipText: root.inspectorExpanded ? "隐藏检查器" : "显示检查器"
                        onClicked: root.inspectorExpanded = !root.inspectorExpanded
                    }

                    Rectangle {
                        readonly property string maturity: root.activePage ? (root.activePage.maturity || "") : ""
                        visible: maturity !== "" && maturity !== "real"
                        Layout.preferredHeight: 22
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: maturityText.implicitWidth + 16
                        radius: 11
                        color: HyTokens.surfacePanelAlt
                        border.width: 1
                        border.color: HyTokens.borderSubtle

                        Text {
                            id: maturityText
                            anchors.centerIn: parent
                            text: parent.maturity === "placeholder" ? "当前不可用" : "部分能力"
                            font.pixelSize: 11
                            font.family: HyTokens.fontFamily
                            color: parent.maturity === "placeholder" ? HyTokens.textSecondary : HyTokens.stateWarning
                        }
                    }
                }
            }

            // #1177 第一阶段：页面路由器。已有可交互原型的页面渲染真实页面
            // （qml/components 下经原型评审验证过的资产），其余页面回退到
            // HyWorkspacePage 静态容器并保持明确占位状态——不用假数据冒充能力。
            Loader {
                id: pageHost
                objectName: "pageHost"
                Layout.fillWidth: true
                Layout.fillHeight: true
                sourceComponent: {
                    switch (root.activePageId) {
                    case "welcome": return welcomePageComponent
                    case "projectNew": return templateEntryPageComponent
                    case "projectImport": return importMigrationPageComponent
                    case "projectStructure": return structureNavPageComponent
                    case "projectOverview": return overviewPageComponent
                    case "projectSettings": return projectSettingsPageComponent
                    case "modelBrowser": return modelBrowserPageComponent
                    case "modelDefinition": return modelDefinitionEditorComponent
                    case "modelInstances": return modelInstanceExplorerComponent
                    case "canvas": return canvasEditorPageComponent
                    case "pageManager": return pageManagerPageComponent
                    case "library": return componentLibraryPageComponent
                    case "dataSources": return dataSourcePageComponent
                    case "tags": return pointImportPageComponent
                    case "bindings": return bindingsActionsPageComponent
                    // Real limited action page: no binding panel or unimplemented logic impersonation.
                    case "actionEditor": return pageNavigationActionComponent
                    case "alarmRules": return alarmRulesPageComponent
                    case "historyTrend": return historyTrendPageComponent
                    case "validation": return validationPageComponent
                    case "preview": return previewSimulationPageComponent
                    case "diagnostics": return onlineDiagnosticsPageComponent
                    case "deployTarget": return deployTargetPageComponent
                    case "publish": return buildReleasePageComponent
                    default: return placeholderPageComponent
                    }
                }
            }

            Connections {
                target: pageHost
                function onLoaded() {
                    // #1177：画布实例就绪后由其自身 ensureCanvasLoaded 完成载入（避免 callLater 早于
                    // Loader 创建实例而跳过载入）。待放置组件/套件也在 ensureCanvasLoaded（载入之后）注入。
                    if (root.canvasActive && pageHost.item
                            && typeof pageHost.item.loadCanvasLayout === "function") {
                        root.ensureCanvasLoaded()
                        root.selectPendingCanvasPage()
                    }
                    // #1177：同步隔离模拟预览开关给画布。
                    if (pageHost.item && ("simulationPreviewEnabled" in pageHost.item)) {
                        pageHost.item.simulationPreviewEnabled = root.simulationPreviewEnabled
                    }
                    // 画布每次切换页签后同步资源树的当前画面身份；用 Shell 侧记录避免
                    // 向 ComponentBehavior:Bound 的页面对象动态写属性（曾经产生 QML 错误）。
                    if (pageHost.item && pageHost.item.switchPage
                            && root._switchConnectedPages.indexOf(pageHost.item) < 0) {
                        pageHost.item.switchPage.connect(root.refreshActiveScreenId)
                        root._switchConnectedPages.push(pageHost.item)
                    }
                    root.refreshActiveScreenId()
                }
            }

            Connections {
                target: root
                function onSimulationPreviewEnabledChanged() {
                    if (pageHost.item && ("simulationPreviewEnabled" in pageHost.item)) {
                        pageHost.item.simulationPreviewEnabled = root.simulationPreviewEnabled
                    }
                }
            }

            Connections {
                target: projectDocumentController
                function onUserComponentsChanged() {
                    root.userCatalogVersion += 1
                }
                // I2：成功变更即时投影资源树。refreshProjectStructure 优先取 editingDocument，
                // 同工程不会重读磁盘覆盖未保存编辑；不再只在保存后手工刷新。
                function onEditingDocumentChanged() {
                    if (root.projectReady) root.refreshProjectStructure()
                }
            }

            // #1177 闭环：标准「打开工程」文件对话框——用户显式选择 .hy，绝不自动选取。
            FileDialog {
                id: openProjectFileDialog
                title: "打开工程"
                nameFilters: ["Huayan Project (*.hy)", "JSON files (*.json)"]
                onAccepted: {
                    // #1177 P0-B/P1：选中 url 在 C++ 边界经 QUrl::toLocalFile() 转换，
                    // 兼容 Windows/macOS/Linux 并正确解码转义，避免手动剥离 file:// 前缀出错。
                    const raw = openProjectFileDialog.selectedFile.toString()
                    const local = projectDocumentController.urlToLocalFile(raw)
                    root.openProjectAt(local)
                }
            }

            // F-08：真实「另存为」——复用控制器 path-targeted saveProject 契约；
            // 用户显式选择位置后，壳级 currentProjectFilePath 切换到该文件，后续保存不再回落 AppData。
            FileDialog {
                id: saveAsFileDialog
                title: "另存工程为"
                fileMode: FileDialog.SaveFile
                nameFilters: ["Huayan Project (*.hy)"]
                onAccepted: {
                    const raw = saveAsFileDialog.selectedFile.toString()
                    const local = projectDocumentController.urlToLocalFile(raw)
                    root.saveProjectToPath(local)
                }
            }

            Component {
                id: welcomePageComponent
                DesignerComponents.HyWelcomePage {
                    anchors.fill: parent
                    workbench: root.workbench
                    currentProjectName: root.currentProject.name || ""
                    projectReady: root.projectReady
                    recentProjects: root.captureReviewMode ? [] : root.realRecentProjects
                    templates: root.newProjectTemplates
                    prototypeMode: true
                    publishBoundary: root.publishBoundary
                    // 可见入口：打开项目、从模板创建、新建空白、返回/关闭当前工程。
                    // newProjectRequested/openSampleRequested/runProjectRequested 仅保留测试兼容，
                    // 不再作为首页可见入口；模板创建统一进入工程模板中心。
                    onNewProjectRequested: root.activatePage("projectNew")
                    onTemplateProjectRequested: root.activatePage("projectNew")
                    onCreateBlankProjectRequested: function(name) { root.requestNewProject(name) }
                    onCreateFromTemplateRequested: function(key, name) { root.createFromTemplate(key, name) }
                    onOpenProjectRequested: root.requestOpenProjectFile()   // 标准文件对话框显式选择 .hy
                    onOpenSampleRequested: root.openTemplateCenter()
                    onOpenRecentRequested: root.openRecentProject(filePath) // 兼容旧入口
                    onOpenRecentRecordRequested: function(recordKey) { root.openRecentRecord(recordKey) }
                    onRecentFavoriteRequested: function(recordKey, selected) { root.setRecentFavorite(recordKey, selected) }
                    onRemoveRecentRequested: function(recordKey) { root.removeMissingRecent(recordKey) }
                    onRecentProbePriorityRequested: function(query, mode) { root.prioritizeRecentProbes(query, mode) }
                    onReturnCurrentProjectRequested: root.navigateTo("project.overview")
                    onCloseCurrentProjectRequested: root.requestCloseCurrentProject()
                    // welcome preview is an engineering action, not a shortcut to
                    // an unrelated mock page when no canonical project exists.
                    onRunProjectRequested: {
                        if (root.projectReady && root.currentProject
                                && root.currentProject.projectId) {
                            root.activatePage("preview")
                        } else {
                            root.lastOpenError = "请先创建或打开有效工程，再进入模拟预览。"
                            root.showStatus(root.lastOpenError)
                        }
                    }
                }
            }

            Component {
                id: overviewPageComponent
                DesignerComponents.HyOverviewPage {
                    anchors.fill: parent
                    workbench: root.workbench
                    // 真实工程上下文（projectOverview 驾驶舱不再使用固定 PLC/HMI 演示）
                    projectName: root.currentProject ? (root.currentProject.name || "") : ""
                    projectFilePath: root.currentProjectFilePath
                    projectReady: root.projectReady
                    projectDirty: root.projectDirty
                    validationRan: root.validationRan
                    validationErrors: root.validationErrors
                    validationWarnings: root.validationWarnings
                    projectPages: root.realProjectPages
                    projectTags: root.projectTags
                    dataSources: root.realDataSources
                    // 任务 B/C 事实聚合为单一 var 投影：既表达「一份工程事实」，
                    // 也避免 qmllint 对未解析类型 HyOverviewPage 的逐属性 missing-property 伪报增长。
                    overviewFacts: {
                        "validationStale": root.validationStale,
                        "validationTime": root.validationTime,
                        "tagCount": root.overviewTagCount,
                        "entryPageId": root.overviewEntryPageId,
                        "entryPageTitle": root.overviewEntryPageTitle,
                        "savedAt": root.overviewSavedAt
                    }
                    // 真实工程投影：统计来自当前工程 ProjectDocument 权威，不取画布快照。
                    pageCount: root.overviewPageCount
                    elementCount: root.overviewElementCount
                    // 驾驶舱"回到欢迎页"→ 壳层路由 welcome(工作区切换只改视图上下文)。
                    onBackToWelcomeRequested: root.navigateTo("project.entry")
                    // 「打开主画面」进入工程默认画面（entryPageId），不是无条件落到画布首页。
                    onOpenCanvasRequested: root.navigateTo("screen.canvas", { screenId: root.overviewEntryPageId })
                    onOpenLibraryRequested: root.navigateTo("component.library")
                    onRunValidationRequested: root.navigateTo("validation")
                    // 概览页「另存为」复用已验证的 path-targeted 保存契约：用户显式选位置后，
                    // 壳级 currentProjectFilePath 切换到该 .hy，后续保存不再回落 AppData。
                    onSaveAsRequested: root.requestSaveProjectFile()
                    onLifecycleActionRequested: function(action) { root.executeLifecycleAction(action) }
                    }
            }

            // 旧的 deviceModel 原型 Component 无正式路由，已移除；正式模型能力由模型定义/实例页承担。

            // #1177 模型创作 UI：合并「规范资产目录（B 接入）+ 本工程用户定义可复用类型」
            // 为单一组件源，使 modelBrowser 定义的类型也进入 library 库并可拖拽实例化（继承类型默认）。

            Component {
                // 领域实现：HyModelDefinitionEditor；此处实例化旧类型名仅为兼容路由与测试身份。
                id: modelDefinitionEditorComponent
                Workspaces.HyModelDefinitionEditor { anchors.fill: parent; shellRoot: root }
            }

            Component {
                // modelBrowser 模型浏览器（历史文件名曾误作 P08ReusableCatalog）。
                id: modelBrowserPageComponent
                Workspaces.HyModelBrowserPage { anchors.fill: parent; shellRoot: root }
            }

            Component {
                // 领域实现：HyModelInstanceExplorer；旧类型名仅作兼容路由与测试身份。
                id: modelInstanceExplorerComponent
                Workspaces.HyModelInstanceExplorer { anchors.fill: parent; shellRoot: root }
            }

            Component {
                id: presentationDefinitionComponent
                Workspaces.HyModelDefinitionEditor {
                    anchors.fill: parent
                    domain: "presentation"
                    shellRoot: root
                }
            }

            Component {
                id: presentationInstancesComponent
                Workspaces.HyModelInstanceExplorer {
                    anchors.fill: parent
                    domain: "screen"
                    shellRoot: root
                }
            }

            Component {
                id: componentLibraryPageComponent
                // 保留正式 library 页根类型与既有组件库交互；非浏览模式用覆盖层承载表现编辑。
                DesignerComponents.HyComponentLibraryPanel {
                    id: libraryPanel
                    anchors.fill: parent
                    assetComponents: {
                        root.userCatalogVersion
                        const builtin = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.assetCatalog)
                            ? (projectDocumentController.assetCatalog().components || [])
                            : []
                        const user = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.userComponentCatalog)
                            ? (projectDocumentController.userComponentCatalog().components || [])
                            : []
                        // 两类组件共用 fromAssetCatalog=true，但安装资产与工程内自定义类型的
                        // 版本语义不同；在合并目录处显式标注来源，避免后续按同一标志误判。
                        return builtin.map(function (c) {
                            return Object.assign({}, c, { catalogSource: "installed" })
                        }).concat(user.map(function (c) {
                            return Object.assign({}, c, { catalogSource: "project" })
                        }))
                    }
                    assetKits: (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.assetCatalog)
                        ? (projectDocumentController.assetCatalog().kits || [])
                        : []
                    onDoubleClicked: function(widgetType, displayName, widgetInfo) {
                        root.insertSharedWidget(widgetType, displayName, widgetInfo)
                    }
                    onKitDoubleClicked: function(kitInfo) { root.insertSharedKit(kitInfo) }

                    Rectangle {
                        anchors.fill: parent
                        z: 20
                        visible: root.libraryMode !== "browse"
                        color: HyTokens.surfaceCanvas
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 42
                                color: HyTokens.surfacePanel
                                border.width: 1; border.color: HyTokens.borderSubtle
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                                    Button {
                                        text: "浏览资产"
                                        onClicked: root.libraryMode = "browse"
                                    }
                                    Button {
                                        text: "表现类型定义"
                                        highlighted: root.libraryMode === "presentationDefinition"
                                        onClicked: root.libraryMode = "presentationDefinition"
                                    }
                                    Button {
                                        text: "图元实例与升级"
                                        highlighted: root.libraryMode === "presentationInstances"
                                        onClicked: root.libraryMode = "presentationInstances"
                                    }
                                    Item { Layout.fillWidth: true }
                                }
                            }
                            Loader {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                sourceComponent: root.libraryMode === "presentationDefinition" ? presentationDefinitionComponent
                                                 : root.libraryMode === "presentationInstances" ? presentationInstancesComponent
                                                                                                : null
                            }
                        }
                    }
                }
            }

            Component {
                id: dataSourcePageComponent
                Workspaces.HyDataSourceManagerPage {
                    anchors.fill: parent
                    hostShell: root
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    // #1177 包 C：绑定真实工程数据源（来自唯一权威控制器），不再使用固定演示源。
                    projectDataSources: root.realDataSources
                }
            }

            Component {
                id: importMigrationPageComponent
                Workspaces.HyProjectImportPage {
                    anchors.fill: parent
                    onOpenProjectRequested: root.requestOpenProjectFile()
                }
            }

            Component {
                id: structureNavPageComponent
                Workspaces.HyProjectStructurePage {
                    anchors.fill: parent
                    // #1177 包 C：绑定真实工程结构（名称与画面），不再使用固定演示工程树。
                    projectName: root.currentProject ? (root.currentProject.name || "") : ""
                    realPages: root.realProjectPages
                    startPageId: root.overviewEntryPageId
                    onOpenPageManagerRequested: root.activatePage("pageManager")
                }
            }

            Component {
                id: pageManagerPageComponent
                Workspaces.HyScreenManagerPage {
                    anchors.fill: parent
                    hostShell: root
                }
            }

            Component {
                id: bindingsActionsPageComponent
                DesignerComponents.HyBindingsActionsPanel {
                    anchors.fill: parent
                    // #1177 阶段 D：绑定编辑器经 hostShell 读写壳共享存储（objectBindings /
                    // selectedObjectId / selectedObjectBindableProperties / bindTagToSelectedObject）。
                    hostShell: root
                    // #1177 建点位→绑点位：下拉消费同一份工程点位定义。
                    projectTags: root.projectTagNames()
                }
            }

            Component {
                id: pageNavigationActionComponent
                Workspaces.HyPageNavigationActionPage {
                    anchors.fill: parent
                    shellRoot: root
                }
            }

            Component {
                // projectNew 新建工程向导：全部出口接到真实工程命令（不创建「页面」）。
                id: templateEntryPageComponent
                DesignerComponents.HyTemplateEntryPanel {
                    anchors.fill: parent
                    currentProjectName: root.currentProject ? (root.currentProject.name || "") : ""
                    projectReady: root.projectReady
                    templates: root.newProjectTemplates
                    onCreateBlankProjectRequested: function(name) { root.requestNewProject(name) }
                    onCreateFromTemplateRequested: function(key, name) { root.createFromTemplate(key, name) }
                    onImportProjectRequested: root.requestOpenProjectFile()
                    onBackToEntryRequested: root.navigateTo("project.entry")
                }
            }

            Component {
                id: projectSettingsPageComponent
                DesignerComponents.HyProjectPanel {
                    anchors.fill: parent
                    tokens: HyTokens
                    currentProjectName: root.currentProject.name || ""
                    currentProjectVersion: root.projectDocumentVersion
                    currentProjectDescription: root.projectDescription
                    currentProjectCreated: root.projectCreatedAt
                    currentProjectModified: root.projectModifiedAt
                    projectTags: root.projectTags
                    onOpenTagsRequested: root.activatePage("tags")
                    targetText: root.projectTarget
                    onTargetTextChanged: {
                        if (targetText !== root.projectTarget) {
                            root.projectTarget = targetText
                            root.projectTargetExplicit = true   // 用户显式选择 ⇒ 允许写回 canonical
                            root.projectDirty = true
                        }
                    }
                    themeIndex: root.projectThemeIndex
                    themeEditable: root.projectThemeEditable
                    // 只认用户真实激活：绑定读回不得被误判成 Theme 编辑。
                    onThemeActivated: function(index) {
                        if (!root.projectThemeEditable) return
                        if (index !== root.projectThemeIndex) {
                            root.projectThemeIndex = index
                            root.projectThemeEdited = true
                            root.projectDirty = true
                        }
                    }
                }
            }

            Component {
                id: canvasEditorPageComponent
                DesignerComponents.HyCanvasPanel {
                    anchors.fill: parent
                    // #1177 版本化模板：把壳引用注入 canvas，使其能把实例快照发布到壳（供 modelInstances 跨页阅读）。
                    shellRoot: root
                    projectId: root.currentProject.projectId || ""
                    projectName: root.currentProject.name || ""
                    // #1177 P0-B：hasProject 必须反映真实会话状态（工程身份非空），
                    // 不得硬编码 true 而伪装已有工程；projectSourcePath 指向被打开/保存的真实文件。
                    hasProject: !!(root.currentProject && root.currentProject.projectId)
                    projectSourcePath: root.currentProjectFilePath
                    objectBindings: root.objectBindings
                    selectedObjectId: root.selectedObjectId
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    simulateValue: root.simulateValue
                    // #1177 模型创作 UI 打磨：来自 modelDefinition/modelInstances 的跳转高亮线索。
                    highlightedComponentType: root.pendingHighlightType
                    highlightedWidgetId: root.pendingHighlightWidgetId
                    onObjectIdentitySelected: {
                        root.selectedObjectId = objectId
                        root.selectedObjectBindableProperties = bindableProperties || []
                        root.selectedObjectLabel = label || ""
                    }
                    // 绑定徽标：按稳定 id 选中图元并切到绑定检查器，让"看到绑定标记"能直接定位。
                    onBindingBadgeClicked: function(widgetId) {
                        if (!widgetId) return
                        const idx = pageHost.item && typeof pageHost.item.findWidgetIndexById === "function"
                            ? pageHost.item.findWidgetIndexById(widgetId) : -1
                        if (idx >= 0 && pageHost.item) {
                            pageHost.item.selectedWidgetIndex = idx
                            pageHost.item.applyWidgetSelection()
                        }
                        root.selectedObjectId = widgetId
                        root.activeInspectorTab = "binding"
                        root.showStatus("已定位到该图元的绑定；可在右侧检查器修改或解除。")
                    }
                    // 画布 Ctrl+S：作为「保存当前页」命令的键位入口（与顶栏保存同一实现）。
                    onSaveRequested: root.saveActivePage()
                }
            }

            Component {
                id: pointImportPageComponent
                DesignerComponents.HyPointManagerPage {
                    anchors.fill: parent
                    // #1177 阶段 D：tags 经 hostShell 读写壳共享绑定存储（与 bindings 一致），
                    // 并在数据/Tag 页常驻呈现跨页绑定健康度（悬空诊断）。
                    hostShell: root
                    selectedObjectId: root.bindingEditorTarget ? root.bindingEditorTarget.widgetId : ""
                    objectBindings: root.objectBindings
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    // #1177 新建点位：点位定义是工程事实投影；页面只发意图，写入由壳执行。
                    projectTags: root.projectTags
                }
            }

            Component {
                id: validationPageComponent
                DesignerComponents.HyValidationErrorPanel {
                    anchors.fill: parent
                    controller: root
                }
            }

            Component {
                id: alarmRulesPageComponent
                Workspaces.HyAlarmRulesEditorPage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    shellRoot: root
                }
            }

            Component {
                id: historyTrendPageComponent
                Workspaces.HyHistoryTrendEditorPage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    shellRoot: root
                }
            }

            Component {
                id: previewSimulationPageComponent
                Workspaces.HyPreviewPage {
                    anchors.fill: parent
                    workbench: root.workbench
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    memberPresentationRefs: root.memberPresentationRefs
                    simulateValue: root.simulateValue
                    currentProject: root.currentProject
                    projectProjection: root.previewProjectProjection
                    projectionBlockReason: root.previewIdentityBlockReason
                    projectFilePath: root.currentProjectFilePath
                    editingRevision: root.currentEditingRevision()
                    validationFactKey: root.currentValidationFactKey()
                }
            }

            Component {
                id: onlineDiagnosticsPageComponent
                Workspaces.HyDiagnosticsPage {
                    anchors.fill: parent
                    projectDocument: (root.projectReady && projectDocumentController.hasEditingSession
                        && String((projectDocumentController.editingDocument.project || {}).projectId || "")
                            === String((root.currentProject || {}).projectId || ""))
                        ? projectDocumentController.editingDocument : ({})
                    editingRevision: root.currentEditingRevision()
                    analysisProvider: (typeof localDiagnosticModel !== "undefined" && localDiagnosticModel.available)
                        ? function(evidence, done) {
                            localDiagnosticModel.analyze(evidence, function(raw) {
                                let result = null
                                try { if (raw) result = JSON.parse(raw) } catch (e) {}
                                done(result)
                            })
                        } : null
                    validationHandler: function(doc) {
                        return projectDocumentController.validateDesignerDocument(doc)
                    }
                }
            }

            Component {
                id: deployTargetPageComponent
                Workspaces.HyDeployTargetPage { anchors.fill: parent; shellRoot: root }
            }

            Component {
                id: buildReleasePageComponent
                Workspaces.HyBuildReleasePage {
                    objectName: "buildReleasePage"
                    anchors.fill: parent
                    projectFilePath: root.currentProjectFilePath
                    projectName: (root.currentProject && root.currentProject.name) ? root.currentProject.name : ""
                    projectDirty: root.projectDirty
                    saveHandler: function () { root.saveActivePage() }
                    exportHandler: function (target) { return root.exportRuntimePackage(target) }
                    publishFormalHandler: function (dir, bundle) { return root.publishFormalPackage(dir, bundle) }
                    publishSignedHandler: function (dir, bundle) { return root.publishFormalPackage(dir, bundle) }
                }
            }

            Component {
                id: placeholderPageComponent
                Workspaces.HyWorkspacePage {
                    anchors.fill: parent
                    pageId: root.activePage ? root.activePage.id : "unassigned"
                    pageTitle: root.activePage ? root.activePage.title : "未选择页面"
                    workspaceTitle: root.activeWorkspace ? root.activeWorkspace.label : ""
                    pageState: root.activePage ? root.activePage.state : "empty"
                    description: {
                        const pid = root.activePage ? root.activePage.id : ""
                        switch (pid) {
                        case "alarmRules":
                            return "告警规则编辑器入口已建立，告警规则定义与业务逻辑引擎协作能力由后续 Atomic Task 实现。"
                        case "historyTrend":
                            return "历史策略与趋势编辑器入口已建立，历史记录策略和趋势分析能力由后续 Atomic Task 实现。"
                        default:
                            return "该页面路由已建立，业务能力将在后续 Atomic Task 中实现。"
                        }
                    }
                }
            }

            Rectangle {
                objectName: "diagnosticsPanelUnit"
                visible: root.workbench.shell.diagnostics.visible
                Layout.fillWidth: true
                Layout.preferredHeight: root.workbench.shell.diagnostics.expanded ? root.problemsHeight : 32
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: HyTokens.borderWidthDefault

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        Layout.leftMargin: HyTokens.spaceMd
                        Layout.rightMargin: HyTokens.spaceMd

                        Text {
                            text: "问题"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeControl
                            font.weight: HyTokens.fontWeightControl
                        }

                        // 计数来自 runValidation 的真实结果，不再写死 0。
                        Text {
                            text: String(root.asNativeArray(root.validationErrors).length
                                         + root.asNativeArray(root.validationWarnings).length)
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                        }

                        Item { Layout.fillWidth: true }

                        HyToolButton {
                            text: root.workbench.shell.diagnostics.expanded ? "收起" : "展开"
                            onClicked: root.problemsVisible = !root.problemsVisible
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: HyTokens.borderSubtle
                        visible: root.workbench.shell.diagnostics.expanded
                    }

                    // 显示 runValidation 的真实结果；未运行校验时给出诚实的空状态，
                    // 不写「AT-02 / 后续任务接入」之类内部阶段说明。
                    ScrollView {
                        id: issueScroll
                        objectName: "diagnosticsIssueScroll"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: HyTokens.spaceSm
                        visible: root.workbench.shell.diagnostics.expanded
                        clip: true
                        contentWidth: availableWidth
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                        ColumnLayout {
                            width: issueScroll.availableWidth
                            spacing: HyTokens.spaceSm
                        Text {
                            Layout.fillWidth: true
                            visible: !root.validationRan || root.asNativeArray(root.validationErrors).length === 0
                            text: root.validationRan && !root.validationStale
                                ? ("当前" + (root.projectDirty ? "编辑草稿" : "已保存工程") + "校验完成 · "
                                   + root.asNativeArray(root.validationErrors).length + " 错误 / "
                                   + root.asNativeArray(root.validationWarnings).length + " 警告"
                                   + (root.projectDirty ? "；保存后方可预览或发布。" : ""))
                                : (root.workbench.lifecycle.summary || "当前工程暂无可展示的校验说明。")
                            color: !root.validationRan ? HyTokens.textSecondary
                                : root.validationStale || root.asNativeArray(root.validationWarnings).length > 0
                                    ? HyTokens.stateWarning : HyTokens.stateGood
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeBody
                            wrapMode: Text.WordWrap
                        }
                        Repeater {
                            // #1177：阻断与警告都呈现，颜色分级；摘要在 validationInfos。
                            model: root.validationRan
                                ? root.asNativeArray(root.validationErrors).concat(root.asNativeArray(root.validationWarnings))
                                : []
                            delegate: Text {
                                required property var modelData
                                Layout.fillWidth: true
                                text: (modelData && modelData.level === "warning" ? "警告 · " : "错误 · ") + String((modelData && modelData.message) ? modelData.message : "")
                                    + (root.issueLocationLabel(modelData) ? "  ↩ " + root.issueLocationLabel(modelData) : "")
                                color: (modelData && modelData.level === "warning")
                                    ? HyTokens.stateWarning : HyTokens.stateCritical
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeBody
                                wrapMode: Text.WordWrap
                                activeFocusOnTab: root.canLocateIssue(modelData)
                                font.underline: activeFocus
                                Keys.onReturnPressed: { if (activeFocusOnTab) root.jumpToIssue(modelData) }
                                Keys.onSpacePressed: { if (activeFocusOnTab) root.jumpToIssue(modelData) }
                                MouseArea {
                                    anchors.fill: parent
                                    enabled: root.canLocateIssue(modelData)
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked: root.jumpToIssue(modelData)
                                }
                            }
                        }
                        }
                    }
                }
            }
        }

        Rectangle {
            // 第四层上下文检查器在所有工作区常驻（用户可折叠）：画布显示图元属性/绑定/状态，
            // 其它工作区显示当前资源对象的工程事实。交互结构不再随页面变化。
            objectName: "globalInspector"
            // 检查器是否出现由 shell 单元契约决定；本层不再根据页面本地拼接可见性。
            visible: root.workbench.shell.inspector.visible && root.effectiveInspectorWidth > 0
            Layout.preferredWidth: visible ? root.effectiveInspectorWidth : 0
            Layout.minimumWidth: visible ? root.effectiveInspectorWidth : 0
            Layout.maximumWidth: visible ? root.effectiveInspectorWidth : 0
            Layout.fillHeight: true
            clip: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            MouseArea {
                objectName: "inspectorResizeHandle"
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 6
                cursorShape: Qt.SplitHCursor
                property real dragStartX: 0
                property int dragStartWidth: 0
                function shellX() { return mapToItem(root.contentItem, mouseX, mouseY).x }
                onPressed: { dragStartX = shellX(); dragStartWidth = root.inspectorWidth; mouse.accepted = true }
                onPositionChanged: {
                    if (!pressed) return
                    root.inspectorWidth = Math.max(280, Math.min(460, dragStartWidth - (shellX() - dragStartX)))
                }
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: HyTokens.controlHeightLg
                    spacing: 0

                    Repeater {
                        // 画布保留图元属性/绑定/状态三页签；其它工作区统一为「上下文」事实页。
                        model: root.canvasActive
                            ? [{ id: "properties", label: "属性" },
                               { id: "binding", label: "绑定" },
                               { id: "state", label: "状态" }]
                            : [{ id: "context", label: "上下文" }]

                        delegate: HyTabItem {
                            required property var modelData
                            Layout.fillWidth: true
                            text: modelData.label
                            selected: root.activeInspectorTab === modelData.id
                            onClicked: root.activeInspectorTab = modelData.id
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: HyTokens.borderSubtle
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceMd

                    // 非画布工作区：上下文检查器显示所选资源对象的真实工程事实，
                    // 由各工作区经 setContextSelection 投影；未选择时诚实空态，不伪造属性。
                    Flickable {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: !root.canvasActive
                        clip: true
                        flickableDirection: Flickable.VerticalFlick
                        boundsBehavior: Flickable.StopAtBounds
                        contentWidth: width
                        contentHeight: ctxColumn.implicitHeight
                        ColumnLayout {
                            id: ctxColumn
                            width: parent.width
                            spacing: HyTokens.spaceMd
                            Text {
                                Layout.fillWidth: true
                                text: root.contextSelection.title || "上下文检查器"
                                color: HyTokens.textPrimary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizePanelTitle
                                font.bold: true
                                wrapMode: Text.WordWrap
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 1
                                color: HyTokens.borderSubtle
                            }
                            Repeater {
                                model: root.contextSelection.fields || []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: HyTokens.spaceSm
                                    Layout.alignment: Qt.AlignTop
                                    Text {
                                        text: modelData.label || ""
                                        Layout.preferredWidth: Math.min(100, implicitWidth)
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeCaption
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.value || ""
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeBody
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: !(root.contextSelection.fields && root.contextSelection.fields.length)
                                text: "在左侧资源或当前工作区选择一个对象，查看其工程事实。\n编辑请在中间的对象编辑器完成；此处不展示未经证实的状态。"
                                color: HyTokens.textSecondary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeBody
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    // ── 真实检查器（canvas 选中图元） ──
                    Item {
                        id: inspectorContainer
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: root.canvasActive
                        readonly property var w: root.activeInspectorWidget
                        readonly property bool hasSel: w !== null
                        readonly property bool isAsset: !!(w && (w.fromAssetCatalog
                                || (w.designerEntryUri && w.designerEntryUri.length > 0)))

                        // 未选中：真实空状态
                        Text {
                            anchors.fill: parent
                            visible: !inspectorContainer.hasSel
                            text: "在画面中点选一个图元，即可编辑其标题、位置、尺寸、组件属性与绑定。"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeBody
                            wrapMode: Text.WordWrap
                        }

                        // 1366×768 下检查器内容（含工业成员引用）超过可视高度，必须可滚动。
                        Flickable {
                            id: inspectorFlick
                            anchors.fill: parent
                            visible: inspectorContainer.hasSel
                            clip: true
                            flickableDirection: Flickable.VerticalFlick
                            boundsBehavior: Flickable.StopAtBounds
                            contentWidth: width
                            contentHeight: inspectorContent.implicitHeight

                        ColumnLayout {
                            id: inspectorContent
                            x: 0
                            y: 0
                            width: inspectorFlick.width
                            visible: inspectorContainer.hasSel
                            spacing: HyTokens.spaceMd

                            // 对象头与具体属性组分层，不重复内部类型编码。
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    Layout.fillWidth: true
                                    text: (inspectorContainer.w && inspectorContainer.w.displayLabel
                                           && String(inspectorContainer.w.displayLabel).length > 0)
                                          ? String(inspectorContainer.w.displayLabel) : "未命名图元"
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizePanelTitle
                                    font.weight: HyTokens.fontWeightTitle
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: {
                                        if (!inspectorContainer.w) return ""
                                        const type = String(inspectorContainer.w.type || "")
                                        const asset = root.objectAppearanceOptions().find(function (c) { return c.type === type })
                                        return asset ? asset.label : "画面图元"
                                    }
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    elide: Text.ElideRight
                                }
                            }

                            // 属性页
                            ColumnLayout {
                                Layout.fillWidth: true
                                visible: root.activeInspectorTab === "properties"
                                spacing: HyTokens.spaceSm

                                // 对象投影：工业对象实例在画面上的图元，显示其身份与成员，
                                // 并允许用户显式选择图元外观（不隐式按名字猜）。
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    visible: !!(inspectorContainer.w && inspectorContainer.w.objectRef)
                                    spacing: HyTokens.spaceSm
                                    Text {
                                        Layout.fillWidth: true
                                        text: "工业对象投影"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: HyTokens.fontSizeBody
                                        font.weight: Font.Medium
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "对象：" + String((inspectorContainer.w && inspectorContainer.w.objectName)
                                                        || (inspectorContainer.w && inspectorContainer.w.objectRef) || "")
                                        color: HyTokens.textSecondary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "类型：" + String((inspectorContainer.w && inspectorContainer.w.objectTypeId) || "")
                                        color: HyTokens.textSecondary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "成员：" + (((inspectorContainer.w && inspectorContainer.w.memberRefs) || []).join("、") || "无")
                                        color: HyTokens.textSecondary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        wrapMode: Text.Wrap
                                    }
                                    HyButton {
                                        objectName: "inspectorOpenIndustrialObject"
                                        Layout.fillWidth: true
                                        text: "编辑工业实例与成员"
                                        variant: "secondary"
                                        onClicked: root.openIndustrialObjectFromCanvas(inspectorContainer.w)
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "图元外观"
                                        color: HyTokens.textSecondary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                    }
                                    ComboBox {
                                        objectName: "inspectorObjectAppearance"
                                        Layout.fillWidth: true
                                        model: root.objectAppearanceOptions()
                                        textRole: "label"
                                        currentIndex: (function () {
                                            const w = inspectorContainer.w
                                            if (!w) return -1
                                            const opts = root.objectAppearanceOptions()
                                            for (let i = 0; i < opts.length; ++i)
                                                if (opts[i].type === w.type) return i
                                            return -1
                                        })()
                                        onActivated: {
                                            const opts = root.objectAppearanceOptions()
                                            if (index >= 0 && index < opts.length) root.applyObjectAppearance(opts[index])
                                        }
                                    }
                                }

                                Text {
                                    text: "基本属性"
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizePanelTitle
                                    font.weight: HyTokens.fontWeightTitle
                                }
                                Text { text: "标题"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeCaption }
                                TextField {
                                    objectName: "inspLabel"
                                    Layout.fillWidth: true
                                    implicitHeight: HyTokens.controlHeightMd
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeBody
                                    color: HyTokens.textPrimary
                                    selectByMouse: true
                                    background: Rectangle {
                                        color: HyTokens.surfacePanel
                                        radius: HyTokens.radiusSm
                                        border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                                        border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                    }
                                    // 初值用只读显示名（label 为空时回退到资产 title），
                                    // 编辑仍写回 canonical label，不改变数据语义。
                                    text: (inspectorContainer.w && inspectorContainer.w.displayLabel)
                                          ? String(inspectorContainer.w.displayLabel) : ""
                                    onEditingFinished: {
                                        if (inspectorContainer.w) root.applyInspectorEdit("label", text)
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: HyTokens.borderWidthDefault
                                    color: HyTokens.borderSubtle
                                }
                                Text {
                                    text: "位置与尺寸（px）"
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizePanelTitle
                                    font.weight: HyTokens.fontWeightTitle
                                }
                                GridLayout {
                                    columns: width >= 276 && HyTokens.fontSizeBody <= 14 ? 4 : 2
                                    rowSpacing: HyTokens.spaceSm
                                    columnSpacing: HyTokens.spaceSm
                                    Layout.fillWidth: true

                                    Text { text: "X"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
                                    SpinBox {
                                        objectName: "inspX"
                                        Layout.fillWidth: true
                                        implicitHeight: HyTokens.controlHeightMd
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeBody
                                        editable: true
                                        background: Rectangle {
                                            color: HyTokens.surfacePanel
                                            radius: HyTokens.radiusSm
                                            border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                                            border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                        }
                                        from: -10000; to: 10000
                                        value: inspectorContainer.w ? inspectorContainer.w.x : 0
                                        onValueModified: {
                                            if (inspectorContainer.w) root.applyInspectorEdit("x", value)
                                        }
                                    }
                                    Text { text: "Y"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
                                    SpinBox {
                                        objectName: "inspY"
                                        Layout.fillWidth: true
                                        implicitHeight: HyTokens.controlHeightMd
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeBody
                                        editable: true
                                        background: Rectangle {
                                            color: HyTokens.surfacePanel
                                            radius: HyTokens.radiusSm
                                            border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                                            border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                        }
                                        from: -10000; to: 10000
                                        value: inspectorContainer.w ? inspectorContainer.w.y : 0
                                        onValueModified: {
                                            if (inspectorContainer.w) root.applyInspectorEdit("y", value)
                                        }
                                    }
                                    Text { text: "宽"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
                                    SpinBox {
                                        objectName: "inspW"
                                        Layout.fillWidth: true
                                        implicitHeight: HyTokens.controlHeightMd
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeBody
                                        editable: true
                                        background: Rectangle {
                                            color: HyTokens.surfacePanel
                                            radius: HyTokens.radiusSm
                                            border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                                            border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                        }
                                        from: 8; to: 10000
                                        value: inspectorContainer.w ? inspectorContainer.w.w : 100
                                        onValueModified: {
                                            if (inspectorContainer.w) root.applyInspectorEdit("w", value)
                                        }
                                    }
                                    Text { text: "高"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
                                    SpinBox {
                                        objectName: "inspH"
                                        Layout.fillWidth: true
                                        implicitHeight: HyTokens.controlHeightMd
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeBody
                                        editable: true
                                        background: Rectangle {
                                            color: HyTokens.surfacePanel
                                            radius: HyTokens.radiusSm
                                            border.width: parent.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
                                            border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                        }
                                        from: 8; to: 10000
                                        value: inspectorContainer.w ? inspectorContainer.w.h : 100
                                        onValueModified: {
                                            if (inspectorContainer.w) root.applyInspectorEdit("h", value)
                                        }
                                    }
                                }

                                // One engineering property, one design-value editor;
                                // source/observation are read-only projections. Both
                                // catalog capabilities may belong to the same property.
                                Text {
                                    Layout.fillWidth: true
                                    visible: inspectorContainer.isAsset && root.inspectorPropertyRows(inspectorContainer.w).length > 0
                                    text: "组件设计属性"
                                    color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeBody
                                    font.bold: true
                                }
                                Text {
                                    objectName: "inspDesignSourceHeader"
                                    Layout.fillWidth: true
                                    visible: inspectorContainer.isAsset && root.inspectorPropertyRows(inspectorContainer.w).length > 0
                                    text: "以下为设计值，不改变绑定来源；现场观测：—（未接入）"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    wrapMode: Text.Wrap
                                }
                                Repeater {
                                    objectName: "inspectorPropRepeater"
                                    model: inspectorContainer.isAsset
                                        ? root.inspectorPropertyRows(inspectorContainer.w)
                                        : []
                                    delegate: ColumnLayout {
                                        id: fieldGroup
                                        required property var modelData
                                        Layout.fillWidth: true
                                        spacing: HyTokens.spaceXs
                                        readonly property var desc: modelData || ({})
                                        readonly property string propId: String(desc.id || "")
                                        readonly property string fieldName: root.propertyReadingName(desc)
                                        readonly property var currentValue: root.componentPropertyValue(inspectorContainer.w, propId, desc.defaultValue)
                                        readonly property string targetKey: root.bindingEditorTarget ? root.bindingEditorTarget.key : ""
                                        readonly property bool boolType: ["bool","boolean"].indexOf(String(desc.valueType || "").toLowerCase()) >= 0
                                        readonly property bool mayEdit: targetKey.length > 0 && !desc.conflict && (desc.editable || desc.bindable)
                                        readonly property var currentSource: root.inspectorPropertySource(inspectorContainer.w, propId)
                                        readonly property var modernIdentity: ModernPresentation.identity((inspectorContainer.w || {}).type, (inspectorContainer.w || {}).assetId)
                                        readonly property bool paletteField: propId === "appearancePalette" && !!modernIdentity
                                        readonly property bool stateField: !!modernIdentity && (modernIdentity.type === "IndustrialStateBadge" && propId === "state"
                                            || modernIdentity.type === "IndustrialMetricReadout" && propId === "status")
                                        readonly property var stateChoices: ModernPresentation.stateChoices()
                                        readonly property var paletteChoices: root.asNativeArray(desc.options || []).filter(value => !!ModernPresentation.palette(value)).map(value => ({
                                            value: value, label: value === "graphite" ? "石墨深色" : value === "light" ? "清晰浅色" : "高对比"
                                        }))
                                        property string fieldError: ""
                                        // A delayed editingFinished must never target the
                                        // next selected widget with the previous edit.
                                        function submitValue(key, raw) {
                                            const r = root.validatePropertyInput(fieldGroup.desc, raw)
                                            fieldGroup.fieldError = r.ok ? "" : r.message
                                            if (!r.ok) return false
                                            if (!root.applyComponentDesignValue(key, fieldGroup.propId, r.value)) {
                                                fieldGroup.fieldError = "当前图元或属性已失效；未写入"
                                                return false
                                            }
                                            return true
                                        }
                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: HyTokens.spaceSm
                                            Text {
                                                Layout.preferredWidth: Math.min(106, implicitWidth)
                                                text: fieldGroup.fieldName + (fieldGroup.desc.bindable ? " · 可绑定" : "")
                                                color: HyTokens.textPrimary
                                                font.pixelSize: HyTokens.fontSizeBody
                                                wrapMode: Text.Wrap
                                            }
                                            Loader {
                                                Layout.fillWidth: true
                                                Layout.minimumWidth: 48
                                                sourceComponent: (fieldGroup.paletteField || fieldGroup.stateField) ? modernDesignEditor : fieldGroup.boolType ? boolDesignEditor : textDesignEditor
                                            }
                                            Text {
                                                visible: !!fieldGroup.desc.unit
                                                text: fieldGroup.desc.unit || ""
                                                color: HyTokens.textSecondary
                                                font.pixelSize: HyTokens.fontSizeCaption
                                            }
                                        }
                                        Component {
                                            id: modernDesignEditor
                                            ComboBox {
                                                id: modernChoice
                                                objectName: fieldGroup.paletteField ? "inspAppearancePalette" : "inspModernState-" + fieldGroup.propId
                                                property string editKey: fieldGroup.targetKey
                                                enabled: fieldGroup.mayEdit
                                                implicitHeight: HyTokens.controlHeightMd
                                                model: fieldGroup.paletteField ? fieldGroup.paletteChoices : fieldGroup.stateChoices
                                                textRole: "label"
                                                valueRole: "value"
                                                currentIndex: {
                                                    const v = fieldGroup.currentValue
                                                    if (fieldGroup.paletteField) return fieldGroup.paletteChoices.findIndex(row => row.value === v)
                                                    if (v === undefined || v === null || String(v) === "") return 0
                                                    const state = ModernStatusSemantics.normalized(v)
                                                    if (state === "unknown" && v !== "unknown") return -1
                                                    return fieldGroup.stateChoices.findIndex(row => row.value === state)
                                                }
                                                displayText: currentIndex >= 0 ? currentText : (fieldGroup.paletteField ? "请选择有效配色" : "未识别状态 · 请选择")
                                                Accessible.name: fieldGroup.paletteField ? "工程表现配色，与工作台主题独立" : "设计状态（非现场值，可用点位绑定）"
                                                Accessible.description: fieldGroup.fieldError
                                                palette.buttonText: HyTokens.textPrimary
                                                palette.text: HyTokens.textPrimary
                                                // Native ComboBox semantics; glyph and focus border follow the established desktop theme roles.
                                                indicator: Text {
                                                    objectName: "modernChoiceIndicator"
                                                    x: modernChoice.width - width - HyTokens.spaceSm
                                                    y: (modernChoice.height - height) / 2
                                                    text: modernChoice.popup.visible ? "▴" : "▾"
                                                    font.pixelSize: HyTokens.fontSizeBody
                                                    color: HyTokens.textPrimary
                                                    Accessible.ignored: true
                                                }
                                                delegate: ItemDelegate {
                                                    id: modernOption
                                                    required property int index
                                                    required property var modelData
                                                    width: modernChoice.width
                                                    text: String(modernOption.modelData.label || "")
                                                    highlighted: modernChoice.highlightedIndex === modernOption.index
                                                    contentItem: Text {
                                                        text: modernOption.text
                                                        color: modernOption.highlighted ? HyTokens.selectionText : HyTokens.textPrimary
                                                        font.pixelSize: HyTokens.fontSizeBody
                                                        verticalAlignment: Text.AlignVCenter
                                                    }
                                                    background: Rectangle {
                                                        color: modernOption.highlighted ? HyTokens.selectionBackground : HyTokens.surfacePanel
                                                    }
                                                }
                                                background: Rectangle {
                                                    radius: HyTokens.radiusSm
                                                    color: HyTokens.surfacePanel
                                                    border.width: modernChoice.activeFocus || modernChoice.popup.visible || fieldGroup.fieldError.length ? HyTokens.focusRingWidth : 1
                                                    border.color: fieldGroup.fieldError.length ? HyTokens.stateCritical
                                                        : (modernChoice.activeFocus || modernChoice.popup.visible ? HyTokens.borderFocus : HyTokens.borderStrong)
                                                }
                                                onActiveFocusChanged: if (activeFocus) editKey = fieldGroup.targetKey
                                                onPressedChanged: if (pressed && !popup.visible) editKey = fieldGroup.targetKey
                                                onActivated: function(index) {
                                                    const choice = modernChoice.model[index]
                                                    if (choice) fieldGroup.submitValue(editKey, choice.value)
                                                }
                                            }
                                        }
                                        Component {
                                            id: textDesignEditor
                                            TextField {
                                                objectName: "inspProp_" + fieldGroup.propId
                                                property string editKey: ""
                                                Component.onCompleted: editKey = fieldGroup.targetKey
                                                implicitHeight: HyTokens.controlHeightMd
                                                enabled: fieldGroup.mayEdit
                                                Accessible.name: fieldGroup.fieldName + " · 设计值" + (fieldGroup.desc.unit ? " " + fieldGroup.desc.unit : "")
                                                Accessible.description: fieldGroup.fieldError
                                                placeholderText: "设计值"
                                                text: (fieldGroup.currentValue === undefined || fieldGroup.currentValue === null) ? "" : String(fieldGroup.currentValue)
                                                background: Rectangle {
                                                    radius: HyTokens.radiusSm
                                                    color: HyTokens.surfacePanel
                                                    border.width: parent.activeFocus || fieldGroup.fieldError.length ? HyTokens.focusRingWidth : 1
                                                    border.color: fieldGroup.fieldError.length ? HyTokens.stateCritical : (parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong)
                                                }
                                                onActiveFocusChanged: if (activeFocus) editKey = fieldGroup.targetKey
                                                onEditingFinished: {
                                                    const original = (fieldGroup.currentValue === undefined || fieldGroup.currentValue === null) ? "" : String(fieldGroup.currentValue)
                                                    if (text === original && editKey === fieldGroup.targetKey) return
                                                    if (!fieldGroup.submitValue(editKey, text)) text = original
                                                }
                                            }
                                        }
                                        Component {
                                            id: boolDesignEditor
                                            CheckBox {
                                                objectName: "inspProp_" + fieldGroup.propId
                                                property string editKey: ""
                                                implicitHeight: HyTokens.controlHeightMd
                                                enabled: fieldGroup.mayEdit
                                                checked: fieldGroup.currentValue === true || fieldGroup.currentValue === "true"
                                                    || fieldGroup.currentValue === 1 || fieldGroup.currentValue === "1"
                                                text: checked ? "开启" : "关闭"
                                                Accessible.name: fieldGroup.fieldName + " · 设计值"
                                                Accessible.description: fieldGroup.fieldError
                                                onPressed: editKey = fieldGroup.targetKey
                                                onClicked: {
                                                    if (!fieldGroup.submitValue(editKey, checked))
                                                        checked = fieldGroup.currentValue === true || fieldGroup.currentValue === "true"
                                                            || fieldGroup.currentValue === 1 || fieldGroup.currentValue === "1"
                                                }
                                            }
                                        }
                                        // This information cannot write anything. The
                                        // existing Binding panel owns complex source edits.
                                        Text {
                                            objectName: "inspSource_" + fieldGroup.propId
                                            Layout.fillWidth: true
                                            visible: fieldGroup.desc.bindable || !!fieldGroup.currentSource.hasSource
                                            text: "来源：" + (fieldGroup.currentSource.source || "—")
                                                + (fieldGroup.currentSource.fallback && fieldGroup.currentSource.fallback !== "不适用"
                                                    ? "\n回退：" + fieldGroup.currentSource.fallback : "")
                                            color: HyTokens.textSecondary
                                            font.pixelSize: HyTokens.fontSizeCaption
                                            wrapMode: Text.Wrap
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            visible: fieldGroup.desc.conflict || fieldGroup.fieldError.length > 0
                                            text: "! " + (fieldGroup.desc.conflict ? "属性定义冲突，禁止修改" : fieldGroup.fieldError)
                                            color: HyTokens.stateCritical
                                            font.pixelSize: HyTokens.fontSizeBody
                                            wrapMode: Text.Wrap
                                            Accessible.role: Accessible.AlertMessage
                                            Accessible.name: text
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    visible: !inspectorContainer.isAsset
                                    spacing: HyTokens.spaceSm
                                    Text { text: "填充色"; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
                                    Button {
                                        objectName: "inspColorBtn"
                                        implicitWidth: 120
                                        implicitHeight: HyTokens.controlHeightMd
                                        background: Rectangle {
                                            radius: HyTokens.radiusMd
                                            border.color: HyTokens.borderSubtle
                                            border.width: HyTokens.borderWidthDefault
                                            color: (inspectorContainer.w && inspectorContainer.w.color) ? inspectorContainer.w.color : "#000000"
                                        }
                                        contentItem: Text {
                                            text: (inspectorContainer.w && inspectorContainer.w.color) ? inspectorContainer.w.color : "#000000"
                                            color: HyTokens.textPrimary
                                            font.family: HyTokens.fontFamily
                                            font.pixelSize: HyTokens.fontSizeCaption
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                        onClicked: colorDialog.open()
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: inspectorContainer.isAsset
                                    text: "工业构件外观由组件自身决定，填充色不可在外部设置。"
                                    color: HyTokens.textDisabled
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                            }

                            // Binding 页：复用既有真实绑定编辑器（与单 Controller Binding 语义一致）。
                            DesignerComponents.HyBindingsActionsPanel {
                                objectName: "bindingActionsPanel"
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: root.activeInspectorTab === "binding"
                                hostShell: root
                                projectTags: root.projectTagNames()
                            }

                            // 状态页：真实只读投影（当前对象已绑定项 + 来源/回退）。
                            ColumnLayout {
                                Layout.fillWidth: true
                                visible: root.activeInspectorTab === "state"
                                spacing: HyTokens.spaceSm
                                Text {
                                    Layout.fillWidth: true
                                    text: "当前对象 Binding（只读）："
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                Repeater {
                                    model: root.inspectorBindings()
                                    delegate: Text {
                                        id: inspectorBindingRow
                                        required property var modelData
                                        Layout.fillWidth: true
                                        text: inspectorBindingRow.modelData.tp.length ? (inspectorBindingRow.modelData.tp + " ← " + inspectorBindingRow.modelData.ref) : "（无）"
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: HyTokens.fontSizeCaption
                                    }
                                }
                            }
                        }
                        }
                    }

                    Item { Layout.fillHeight: true; visible: !root.canvasActive }
                }

                ColorDialog {
                    id: colorDialog
                    objectName: "inspColorDialog"
                    selectedColor: (function () {
                        const w = root.activeInspectorWidget
                        return (w && w.color) ? w.color : "#000000"
                    })()
                    onAccepted: root.applyInspectorEdit("color", colorDialog.color)
                }
            }
        }
    }

    // ── #1177 P0-B Task1：未保存修改确认对话框（保存 / 放弃 / 取消），鼠标可操作 ──
    Popup {
        id: openConfirmDialog
        anchors.centerIn: parent
        modal: true
        focus: true
        closePolicy: Popup.NoAutoClose
        width: 520
        height: 240
        visible: root.openConfirm.active
        background: Rectangle {
            color: HyTokens.surfacePanel
            radius: HyTokens.radiusMd
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault
        }
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16
            Text {
                text: "未保存的修改"
                color: HyTokens.textPrimary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeControl
                font.bold: true
            }
            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: root.openConfirm.action === "open"
                    ? ("工程「" + (root.openConfirm.label || "其他工程") + "」有未保存的修改。是否在打开前保存？")
                    : (root.openConfirm.action === "new"
                        ? "当前工程有未保存的修改。是否在新建工程前保存？"
                        : (root.openConfirm.action === "template"
                            ? "当前工程有未保存的修改。是否在从模板创建新工程前保存？"
                            : (root.openConfirm.action === "close"
                                ? "当前工程有未保存的修改。是否在关闭工程前保存？"
                                : "当前工程有未保存的修改。是否在退出前保存？")))
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeBody
                wrapMode: Text.Wrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 12
                Button {
                    objectName: "openConfirmSave"
                    text: "保存"
                    font.family: HyTokens.fontFamily
                    background: Rectangle { color: HyTokens.brandPrimary; radius: HyTokens.radiusSm }
                    contentItem: Text { text: "保存"; color: HyTokens.textOnAccent; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.family: HyTokens.fontFamily }
                    onClicked: root.confirmOpenSave()
                }
                Button {
                    objectName: "openConfirmDiscard"
                    text: "放弃"
                    font.family: HyTokens.fontFamily
                    background: Rectangle { color: HyTokens.surfaceCanvas; radius: 6; border.color: HyTokens.borderSubtle; border.width: 1 }
                    contentItem: Text { text: "放弃"; color: HyTokens.textPrimary; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.family: HyTokens.fontFamily }
                    onClicked: root.confirmOpenDiscard()
                }
                Button {
                    objectName: "openConfirmCancel"
                    text: "取消"
                    font.family: HyTokens.fontFamily
                    background: Rectangle { color: HyTokens.surfaceCanvas; radius: 6; border.color: HyTokens.borderSubtle; border.width: 1 }
                    contentItem: Text { text: "取消"; color: HyTokens.textPrimary; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.family: HyTokens.fontFamily }
                    onClicked: root.confirmOpenCancel()
                }
            }
        }
        Keys.onReturnPressed: root.confirmOpenSave()
        Keys.onEscapePressed: root.confirmOpenCancel()
        onVisibleChanged: if (visible) forceActiveFocus()
    }
}
