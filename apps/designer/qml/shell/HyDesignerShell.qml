pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import QtQuick.Dialogs
import Huayan.DesignSystem 1.0
import "../workspaces" as Workspaces
import "../components" as DesignerComponents

ApplicationWindow {
    id: root
    objectName: "HyDesignerShell"

    width: 1920
    height: 1080
    minimumWidth: 1280
    minimumHeight: 720
    visible: true
    title: "Huayan Designer"
    color: HyTokens.surfaceCanvas
    // #1177 P0-B：进程退出前保护——存在未保存修改且未获准关闭时，拦截关闭并弹出 保存/放弃/取消 确认。
    onClosing: function(close) {
        if (!root._allowClose && root.currentProject && root.currentProject.projectId && root.projectDirty) {
            close.accepted = false
            root.openConfirm = { active: true, action: "exit", filePath: "", label: "" }
        }
    }

    readonly property int workspaceCount: 7
    readonly property int pageCount: 23
    readonly property int activityBarWidth: 72
    readonly property int contextTreeWidth: 248
    readonly property int inspectorWidth: 320
    readonly property int problemsHeight: 156

    property string activeWorkspaceId: "project"
    // #1177 #1：启动进入 P01（启动与项目选择），不自动进入项目驾驶舱（P04）；
    // 无显式启动参数且不打开工程时，用户停留在 P01 选择界面。
    property string activePageId: "P01"
    // 原型设计流：P12 组件库双击组件 → 记录待放置组件名，跳转 P11 后由 pageHost.onLoaded 注入到画布本地模型。
    property string pendingCanvasWidgetLabel: ""
    // #1177 模型创作 UI 打磨：P08（按类型）/ P09（按实例）跳转 P11 时携带的高亮线索，注入到画布本地模型。
    property string pendingHighlightType: ""
    property string pendingHighlightWidgetId: ""
    // #1177 GUI 打磨：P09「删除某类型的全部实例」跳转 P11 时携带的待删除类型线索（载入后由 P11 应用）。
    property string pendingDeleteType: ""
    // #1177 GUI 打磨：当前选中的可复用类型（跨页持久），供 P09 高亮其 where-used 分组、P11 高亮其实例，
    // 实现「类型→实例实时联动」。与 pendingHighlight* 不同：本属性不被导航清理，跨页保持。
    property string selectedComponentType: ""

    // #1177 U1：真正打开/创建单一 canonical 工程（接入已有 projectDocumentController），
    // 不以跳到驾驶舱代替。生产 Shell 此前完全未接控制器；本属性承载当前工程会话。
    property var currentProject: ({})
    property bool projectReady: false
    // #1177 P0-B：当前工程被打开/加载时的真实源文件路径（外部打开=被打开路径；保存后=AppData projectFilePath）。
    // 画布 loadCanvasLayout 优先从此路径读取，避免回到 AppData 稳定路径导致外部打开的工程画布加载失败。
    property string currentProjectFilePath: ""
    // #1177 闭环：真实最近工程列表（来自 projectDocumentController.listProjects），供 P01「继续开发」选择，
    // 替换此前硬编码 mock；QML 不得各自建长期工程副本，recent 列表由唯一控制器权威提供。
    property var realRecentProjects: []
    // #1177 闭环：记录画布已载入的工程身份；仅当工程身份变化时才自动从 .hy 载入画布，
    // 避免每次进入 P11 都冲掉内存未保存编辑（破坏 U2 共享身份），同时保证「重开核对」恢复几何/绑定。
    property string _canvasLoadedProjectId: ""
    // #1177 P0-B #4：打开工程前的快照（失败回滚用）与待敲定的新工程身份。
    property var _preOpen: null
    property var _pendingProject: null
    // #1177 P0-B Task1：当前工程是否存在未保存修改；切换工程时据此触发 保存/放弃/取消 确认。
    property bool projectDirty: false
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

    // 已批准《Designer 信息架构与页面基线》：启动不自动选择或创建工程。
    // P01 由用户明确选择「新建 / 继续 / 导入 / 示例」后才改变当前工程身份。
    // 这里仅初始化「无工程」真实状态，并投影本地工程列表供 P01「继续开发」选择（不自动打开）。
    function ensureCurrentProject() {
        if (!projectDocumentController) return
        // #1177 #5：启动/重置时清空上一工程遗留的跨页状态，避免状态污染。
        root.currentProject = { projectId: "", name: "", status: "" }
        root.currentProjectFilePath = ""
        root.projectReady = false
        root._canvasLoadedProjectId = ""
        root.objectBindings = ({})
        root.selectedObjectId = ""
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        root.refreshRecentProjects()
    }
    Component.onCompleted: root.ensureCurrentProject()
    property string activeInspectorTab: "properties"
    property string selectedObjectId: ""
    // #1177 展示闭环：检查器真正接上画布选中对象。inspectorRevision 在几何/属性变更后自增，
    // 驱动右侧检查器重新读取选中实例的当前值（Qt JS 对象内字段变化不触发属性通知）。
    property int inspectorRevision: 0
    property var inspectorTags: (typeof tagManager !== "undefined" && tagManager
                                 && typeof tagManager.getAllTags === "function")
                                ? tagManager.getAllTags() : []
    function inspectorCanvas() {
        var it = pageHost.item
        return (root.activePageId === "P11" && it && ("updateWidgetPos" in it)) ? it : null
    }
    function inspectorWidget() {
        root.inspectorRevision
        const c = root.inspectorCanvas()
        if (!c || !c.selectedWidget) return null
        return c.selectedWidget
    }
    // 右侧检查器编辑：按字段写回画布当前选中实例，立即重绘并标记未保存。
    function applyInspectorEdit(field, value) {
        const c = root.inspectorCanvas()
        if (!c) return
        const i = c.selectedWidgetIndex
        if (typeof i !== "number" || i < 0) return
        if (field === "label") c.renameSelectedWidget(String(value))
        else if (field === "x") c.updateWidgetPos(i, Number(value), c.selectedWidget.y)
        else if (field === "y") c.updateWidgetPos(i, c.selectedWidget.x, Number(value))
        else if (field === "w") c.resizeWidget(i, Number(value), c.selectedWidget.h)
        else if (field === "h") c.resizeWidget(i, c.selectedWidget.w, Number(value))
        else if (field === "color") c.setWidgetColor(i, value)
        else {
            const patch = {}
            patch[field] = value
            c.updateWidgetProperties(i, patch)
        }
        root.inspectorRevision += 1
    }
    // P01「样例」直接打开随程序安装的参考泵工程（不再跳到空白模板页）。
    function openBundledSample() {
        const p = (typeof bundledSampleProjectPath !== "undefined" && bundledSampleProjectPath)
            ? String(bundledSampleProjectPath) : ""
        if (p.length > 0 && root.openProjectAt(p)) {
            root.activatePage("P11")
            return
        }
        // 未随安装提供样例（如无头测试环境）时回退到模板入口，保持既有路由语义。
        root.activatePage("P02")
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
    // #1177 U2：跨页共享编辑对象身份（P12 插入 → P11 编辑 → P14/15 Tag/Binding 同一身份）。
    // 各页围绕同一 objectId 协作：selectedObjectId 持有当前选中身份，objectBindings 存该身份的 Tag 绑定。
    property var objectBindings: ({})            // objectId -> [ {sourceRef, targetProperty, sourcePath, fallbackValue}, ... ]
    property var selectedObjectBindableProperties: []   // 选中构件可绑定的运行态属性（资产 bindingModels 的 targetProperty 集合）
    property string selectedObjectLabel: ""
    property string pendingCanvasObjectId: ""    // P12 插入生成的稳定对象身份，供 P11 注入
    property var pendingCanvasWidgetInfo: ({})  // P12 双击携带的资产组件信息（designerEntryUri 等），供 P11 注入
    property var pendingCanvasKitInfo: ({})     // P12 双击携带的资产套件信息（componentIds 等），供 P11 注入
    property int _sharedObjectSeq: 0
    // #1177 模型创作：用户定义可复用类型集合版本号；P12 库合并绑定依赖它，类型变化即重算。
    property int userCatalogVersion: 0
    // #1177 模型实例与影响（P09）：画布载入/保存后发布的实例快照（来自 P11 真实几何/继承信息）。
    property var lastCanvasWidgets: []

    // P12 双击组件时调用：生成稳定 objectId，持有选中身份，记录待放置组件（含资产信息），跳转 P11。
    function insertSharedWidget(type, label, widgetInfo) {
        if (!projectDocumentController) return ""
        root._sharedObjectSeq += 1
        const oid = "obj-" + root._sharedObjectSeq
        root.selectedObjectId = oid
        root.pendingCanvasObjectId = oid
        root.pendingCanvasWidgetLabel = label || type
        root.pendingCanvasWidgetInfo = widgetInfo || {}
        root.activatePage("P11")
        return oid
    }
    // #1177 版本化模板：P09「变更影响」升级某画布实例到类型当前定义时，记录待升级实例并跳 P11，
    // 由 P11 的 loadCanvasLayout 在载入后应用（避免跨页方法调用，qml-lint 友好）。
    property string pendingUpgradeWidgetId: ""
    // #1177 阶段 B（套件）：P12 双击套件 → 记录待放置套件（componentIds），跳转 P11，onLoaded 后由 P11.addCanvasKit 展开。
    function insertSharedKit(kitInfo) {
        if (!projectDocumentController) return
        root.pendingCanvasKitInfo = kitInfo || {}
        root.activatePage("P11")
    }
    // P15 绑定编辑：把 (sourceRef 标签, targetProperty 构件属性) 绑到当前选中对象身份。
    // 形状与 IndustrialPumpRuntime 等 live 组件消费的 bindingModels 一致（{sourceRef, targetProperty}），
    // 同一 targetProperty 的用户绑定覆盖既有（去重），使画布组件按用户绑定显示 live 值。
    // #1177 展示闭环：记录会话内某对象被用户编辑过的 targetProperty，
    // 供保存合并识别「显式解除」（投影为空数组时旧绑定不得复活）。
    property var bindingTouchedTps: ({})
    function noteBindingTouched(oid, tp) {
        if (!oid || !tp) return
        const m = Object.assign({}, root.bindingTouchedTps)
        const arr = (m[oid] && typeof m[oid].length === "number") ? Array.prototype.slice.call(m[oid]) : []
        if (arr.indexOf(String(tp)) < 0) arr.push(String(tp))
        m[oid] = arr
        root.bindingTouchedTps = m
    }
    // P15 编辑投影必须同步进画布 widget 的 bindingModels，否则 saveCanvasLayout 落盘时
    // 绑定丢失，用户「保存 → 关闭 → 重开」后关联消失。按 targetProperty 覆盖正式绑定。
    function syncWidgetBindingsToCanvas(oid) {
        var canvas = pageHost.item
        if (!canvas) return
        const widgetsKey = "canvasWidgets"
        const widgets = canvas[widgetsKey]
        if (!widgets || typeof widgets.length !== "number") return
        const projRaw = root.objectBindings[oid]
        if (projRaw === undefined) return
        const proj = Array.isArray(projRaw) ? projRaw : [projRaw]
        const touched = root.bindingTouchedTps[oid] || []
        const covered = {}
        for (let k = 0; k < touched.length; ++k) covered[String(touched[k])] = true
        for (let k = 0; k < proj.length; ++k)
            if (proj[k] && proj[k].targetProperty) covered[String(proj[k].targetProperty)] = true
        const ws = widgets.slice()
        for (let i = 0; i < ws.length; ++i) {
            const w = ws[i]
            if (!w || w.id !== oid) continue
            const formal = (w.bindingModels && typeof w.bindingModels.length === "number") ? w.bindingModels : []
            const kept = []
            for (let k = 0; k < formal.length; ++k) {
                const m = formal[k]
                const tp = (m && m.targetProperty) ? String(m.targetProperty) : ""
                if (tp && covered[tp]) continue
                kept.push(m)
            }
            for (let k = 0; k < proj.length; ++k) {
                const b = proj[k]
                if (!b || !b.targetProperty) continue
                kept.push({ id: oid + "-binding-" + b.targetProperty, sourceType: "tag",
                            sourceRef: b.sourceRef, sourcePath: b.sourcePath || "value",
                            targetProperty: b.targetProperty, enabled: true })
            }
            ws[i] = Object.assign({}, w, { bindingModels: kept })
            canvas[widgetsKey] = ws
            return
        }
    }
    function bindTagToSelectedObject(sourceRef, targetProperty, sourcePath, fallbackValue) {
        if (root.selectedObjectId.length === 0 || !sourceRef) return
        // 兼容旧单参数调用（仅传 tag）：以 tag 名作为默认 targetProperty。
        const tgt = targetProperty || String(sourceRef)
        const prev = root.objectBindings[root.selectedObjectId] || []
        const filtered = prev.filter(b => !(b && b.targetProperty === tgt))
        filtered.push({ sourceRef: sourceRef, targetProperty: tgt,
                        sourcePath: sourcePath || "", fallbackValue: fallbackValue || "" })
        const all = Object.assign({}, root.objectBindings)
        all[root.selectedObjectId] = filtered
        root.objectBindings = all
        root.noteBindingTouched(root.selectedObjectId, tgt)
        root.syncWidgetBindingsToCanvas(root.selectedObjectId)
        root.inspectorRevision += 1
    }
    // 解除某 targetProperty 的绑定。
    function unbindTagFromSelectedObject(targetProperty) {
        if (root.selectedObjectId.length === 0) return
        const prev = root.objectBindings[root.selectedObjectId] || []
        const filtered = prev.filter(b => !(b && b.targetProperty === targetProperty))
        const all = Object.assign({}, root.objectBindings)
        all[root.selectedObjectId] = filtered
        root.objectBindings = all
        root.noteBindingTouched(root.selectedObjectId, targetProperty)
        root.syncWidgetBindingsToCanvas(root.selectedObjectId)
        root.inspectorRevision += 1
    }
    // #1177 U4 可诊断性（审查要求：移除 Binding source → P19 显示明确问题并可跳回具体对象）。
    // tagCatalog = 工程当前已导入的点表（数据源）；绑定若引用其中不存在的 tag，即“Binding source 被移除”。
    property var tagCatalog: ["pump.current", "tank.level", "motor.status", "valve.position", "flow.rate", "pump.vibration"]
    property var validationErrors: []
    property var validationWarnings: []
    property var validationInfos: []
    // P14「无点位演示」开关调用：true=恢复点目录；false=清空（模拟数据源被移除）。
    function setPointsAvailable(available) {
        root.tagCatalog = available
            ? ["pump.current", "tank.level", "motor.status", "valve.position", "flow.rate", "pump.vibration"]
            : []
    }
    // 扫描跨页绑定，找出引用了已不存在数据源（tag 不在 tagCatalog）的悬空绑定。
    function runValidation() {
        const errs = []
        const obs = root.objectBindings || {}
        for (const oid in obs) {
            const binds = obs[oid] || []
            for (const b of binds) {
                const ref = (b && typeof b === "object") ? b.sourceRef : b
                if (!ref) continue
                const tagExists = (typeof tagManager !== "undefined" && tagManager && tagManager.hasTag(ref))
                                || (root.tagCatalog.indexOf(ref) >= 0)
                if (!tagExists) {
                    errs.push({
                        level: "error",
                        message: "对象 " + oid + " 绑定的数据源 '" + ref + "' 已不存在（点位已被移除）：请重新绑定或删除该绑定。",
                        sourceFb: ref,
                        objectId: oid,
                        targetPageId: "P15"
                    })
                }
            }
        }
        root.validationErrors = errs
        root.validationWarnings = []
        root.validationInfos = errs.length === 0
            ? [{ level: "info", message: "未检测到悬空绑定：所有跨页数据源绑定均指向已存在的点位。", sourceFb: "", objectId: "", targetPageId: "" }]
            : []
        return errs
    }
    // 从 P19 问题行跳回具体对象：选定身份并切到绑定管理页，便于修复。
    function jumpToIssue(issue) {
        if (!issue) return
        if (issue.objectId) root.selectedObjectId = issue.objectId
        root.activatePage(issue.targetPageId || "P14")
    }
    // #1177 U3：主工具栏「保存」→ 触发当前活动页（P11 画布）经 projectDocumentController 真实落盘 .hy。
    function saveActivePage() {
        const it = pageHost.item
        if (it && typeof it.saveCanvasLayout === "function") {
            const ok = it.saveCanvasLayout()
            if (ok) root.projectDirty = false   // #1177 P0-B Task1：保存成功清除未保存标记
            return ok
        }
        return false
    }
    // #1177 闭环：真实「新建工程」——经唯一持久化 Authority 创建新 canonical 工程身份（.hy），
    // 切换当前工程并进入画布；不再以跳到模板页代替真实创建。
    // #1177 闭环：进入 P11 时按需从 .hy 载入画布——仅当工程身份变化（_canvasLoadedProjectId
    // 与当前 projectId 不同）才载入，既保证「重开核对」恢复几何/绑定，又不冲掉内存未保存编辑。
    // #1177：待放置组件/套件在画布就绪后注入（且位于载入之后，避免被覆盖）。
    function applyPendingCanvasInserts(it) {
        if (root.pendingCanvasWidgetLabel !== "") {
            if (it && typeof it.addCanvasWidget === "function")
                it.addCanvasWidget(root.pendingCanvasWidgetLabel, 240, 150, root.pendingCanvasObjectId, root.pendingCanvasWidgetInfo)
            root.pendingCanvasWidgetLabel = ""
            root.pendingCanvasObjectId = ""
            root.pendingCanvasWidgetInfo = {}
            root.projectDirty = true   // #1177 P0-B Task1：注入组件即产生未保存修改
        }
        if (root.pendingCanvasKitInfo && root.pendingCanvasKitInfo.componentIds && root.pendingCanvasKitInfo.componentIds.length > 0) {
            if (it && typeof it.addCanvasKit === "function")
                it.addCanvasKit(root.pendingCanvasKitInfo, 120, 90)
            root.pendingCanvasKitInfo = {}
            root.projectDirty = true
        }
    }
    function ensureCanvasLoaded() {
        if (root.activePageId !== "P11") return
        if (!root.currentProject || !root.currentProject.projectId) return
        const it = pageHost.item
        if (it && typeof it.loadCanvasLayout === "function"
                && root._canvasLoadedProjectId !== root.currentProject.projectId) {
            const ok = it.loadCanvasLayout()
            // #1177 P0-B #3：仅当画布真实载入成功才敲定会话；失败则回滚到打开前的旧工程
            // （保留原身份与未保存数据），保证工程会话与画布加载状态一致、打开失败不标记成功。
            if (ok) {
                root._canvasLoadedProjectId = root.currentProject.projectId
                // currentProject 已在 _doOpen 写入；此处仅敲定会话就绪状态（#1177 #3 一致性）。
                root.projectReady = true
                root.projectDirty = false   // #1177 P0-B Task1：成功打开后无未保存修改
                root.lastOpenError = ""      // #1177 P0-B Task1：成功打开清除失败标记
                root.refreshRecentProjects()
                root._pendingProject = null
                root._preOpen = null
            } else if (root._pendingProject) {
                // #1177 P0-B Task1 #4/#6/#5：画布载入失败 → 完整回滚到打开前的旧工程 A。
                // 不仅回滚 QML 属性，还要恢复 Controller 内部工程状态（用户定义类型等）：
                // 通过重新 loadProject(A)（下面 it.loadCanvasLayout() 会调用）把 A 的定义等
                // 内部状态恢复，避免随后保存 A 时把失败工程 B 的定义写入 A 文件。
                const po = root._preOpen || {}
                // 先清除属于失败工程 B 的待注入组件，避免错误工程内容泄漏（Task1 #5）。
                root.pendingCanvasWidgetLabel = ""
                root.pendingCanvasObjectId = ""
                root.pendingCanvasWidgetInfo = {}
                root.pendingCanvasKitInfo = {}
                root.currentProject = po.project
                root.currentProjectFilePath = po.path
                root.projectReady = po.ready
                root.objectBindings = po.bindings
                root.selectedObjectId = po.selId
                root.selectedObjectBindableProperties = po.selProps
                root.selectedObjectLabel = po.selLabel
                // 重新载入 A：恢复画布内容与 Controller 内部状态（用户定义类型等）。
                if (it && typeof it.loadCanvasLayout === "function") it.loadCanvasLayout()
                root._canvasLoadedProjectId = (po.project && po.project.projectId) ? po.project.projectId : ""
                root._pendingProject = null
                root._preOpen = null
                root.lastOpenError = "打开失败：画布载入错误 " + (po.path || "")
                root.showStatus(root.lastOpenError)
            }
            // else：非待切换的画布载入失败（如新建工程尚无 .hy、合法空工程）→ 不降级有效工程就绪态。
        }
        // #1177：无论是否重新载入，待放置组件/套件都在画布就绪后注入（位于载入之后，避免被覆盖）。
        applyPendingCanvasInserts(it)
    }
    function createAndOpenNewProject(name) {
        if (!projectDocumentController) return
        // #1177 #5：新建前先清空上一工程遗留的跨页状态。
        root.objectBindings = ({})
        root.selectedObjectId = ""
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        root._canvasLoadedProjectId = ""
        let p = {}
        try { p = projectDocumentController.createProject(name || "未命名工程", "原型优先演示工程", "designer") || {} } catch (e) { p = {} }
        // #1177 #2：创建成功才更新工程身份、置就绪并进入画布；失败不得谎称就绪或进入 P11。
        if (p && p.projectId) {
            root.currentProject = { projectId: p.projectId, name: p.name, status: p.status || "" }
            root.currentProjectFilePath = projectDocumentController.projectFilePath(p.projectId)
            root.projectReady = true
            root.projectDirty = false   // 新建工程为干净状态
            root.refreshRecentProjects()
            root.activatePage("P11")
        } else {
            root.showStatus("新建工程失败：未获得工程身份")
        }
    }
    // #1177 闭环：真实「打开工程」——经控制器 loadProject 读回 canonical 文档，切换当前工程并进入画布；
    // 进入 P11 时 ensureCanvasLoaded 在工程身份变化后自动 reload（_canvasLoadedProjectId 守卫），实现「重开核对」。
    // #1177 P0-B Task1：openProjectAt 为调度入口——存在未保存修改时先进入 保存/放弃/取消 确认；
    // 实际打开逻辑见 _doOpen。
    function openProjectAt(filePath) {
        if (!projectDocumentController || !filePath) return false
        if (root.currentProject && root.currentProject.projectId && root.projectDirty) {
            root.openConfirm = { active: true, action: "open", filePath: filePath, label: filePath }
            return false
        }
        return root._doOpen(filePath)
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
        return true
    }
    // #1177 P0-B Task1：用户选择「取消」→ 保留当前工程（含未保存修改），不执行待定动作（含退出则保持应用打开）。
    function confirmOpenCancel() {
        root.openConfirm = { active: false, action: "", filePath: "", label: "" }
    }
    // #1177 P0-B Task1：用户选择「放弃」→ 不保存，直接执行待定动作（打开目标 / 新建 / 退出）。
    function confirmOpenDiscard() {
        const act = root.openConfirm.action
        const f = root.openConfirm.filePath
        root.openConfirm = { active: false, action: "", filePath: "", label: "" }
        root._performPendingAction(act, f)
    }
    // #1177 P0-B Task1：用户选择「保存」→ 先保存当前工程；只有保存确实成功才执行待定动作，否则保留原工程并报错。
    function confirmOpenSave() {
        const act = root.openConfirm.action
        const f = root.openConfirm.filePath
        root.openConfirm = { active: false, action: "", filePath: "", label: "" }
        const ok = root.saveActivePage()   // 真实落盘；成功会清 projectDirty 并返回 true
        if (!ok) {
            // #1177 P0-B A：保存失败 → 保留原工程身份、全部未保存编辑、dirty 状态与用户上下文，明确报错，不执行待定动作。
            root.lastOpenError = "保存失败：未保存当前工程，已取消操作"
            root.showStatus(root.lastOpenError)
            return false
        }
        root._performPendingAction(act, f)
        return true
    }
    // #1177 P0-B：执行确认后的待定动作（打开 / 新建 / 退出）。
    function _performPendingAction(act, f) {
        if (act === "open") {
            root._doOpen(f)
        } else if (act === "new") {
            root.createAndOpenNewProject(root._pendingNewName)
        } else if (act === "exit") {
            root._exitRequested = true
            root._allowClose = true
            if (root.allowRealQuit !== false) root.close()
        }
    }
    // #1177 P0-B Task1：实际打开逻辑（不含确认）。成功切换由 ensureCanvasLoaded 在画布载入后敲定；
    // 失败则回滚到打开前的旧工程（含 Controller 内部状态），见 ensureCanvasLoaded。
    function _doOpen(filePath) {
        if (!projectDocumentController || !filePath) return false
        const doc = projectDocumentController.loadProject(filePath)
        if (!(doc && doc.project && doc.project.projectId)) {
            root.lastOpenError = "打开失败：未读取到工程身份 " + filePath
            root.showStatus(root.lastOpenError)
            return false   // 旧工程会话保持不变（#1177 #4：失败不得覆盖有效编辑上下文）
        }
        // #1177 #4/#3：快照旧工程会话；待画布真实载入成功后才敲定新身份，失败则回滚，
        // 避免打开失败覆盖有效编辑上下文（不依赖同步载入，规避 loader/绑定时序）。
        root._preOpen = {
            project: root.currentProject, path: root.currentProjectFilePath,
            ready: root.projectReady, bindings: root.objectBindings,
            selId: root.selectedObjectId, selProps: root.selectedObjectBindableProperties,
            selLabel: root.selectedObjectLabel
        }
        root._pendingProject = { projectId: doc.project.projectId, name: doc.project.name }
        // #1177 #5：打开前清空上一工程遗留的跨页状态，避免状态污染。
        root.objectBindings = ({})
        root.selectedObjectId = ""
        root.selectedObjectBindableProperties = []
        root.selectedObjectLabel = ""
        root._canvasLoadedProjectId = ""   // 强制画布在工程身份变化后重新载入
        // 立即写入新工程身份，使进入 P11 后 ensureCanvasLoaded 可推进；projectReady 待画布载入成功再置 true（#1177 #3）。
        root.currentProject = { projectId: doc.project.projectId, name: doc.project.name, status: "" }
        root.currentProjectFilePath = filePath
        root.projectReady = false
        root.projectDirty = false   // 载入的工程与磁盘一致，未保存状态清零
        root.activatePage("P11")           // 进入 P11；画布在工程身份变化后由 ensureCanvasLoaded 异步载入
        return true
    }
    // #1177 闭环：真实「打开工程」经标准文件对话框由用户显式选择 .hy，再 openProjectAt 载入，
    // 绝不自动选取最近工程（避免未经确认自动打开）。对话框无工程会话时不可用。
    function requestOpenProjectFile() {
        if (typeof openProjectFileDialog !== "undefined" && openProjectFileDialog) openProjectFileDialog.open()
    }
    // 由 listProjects 投影出 P01「继续开发」真实列表（name/path/tag），不缓存工程事实。
    function refreshRecentProjects() {
        let list = []
        try { list = projectDocumentController.listProjects() } catch (e) { list = [] }
        root.realRecentProjects = (list || []).map(function (p) {
            return { name: p.name || p.projectId, path: projectDocumentController.projectFilePath(p.projectId), tag: p.status || "工程" }
        })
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
    // 作为可交付演示的边界证据。真实接入与模拟预览的边界在此显式定义，发布时只替换 mock 数据源。
    readonly property var publishBoundary: ({
        real: [
            "工程会话接入 (ProjectDocumentController：listProjects / getProject / createProject)",
            "画布几何/属性真实落盘 (.hy：saveProject / loadProject，借道 presentation.pages[].items)",
            "跨页共享编辑对象身份 (objectId：P12 插入 → P11 编辑 → P14/15 Tag 绑定同一身份)"
        ],
        mock: [
            "演示数据源 (simulateValue：纯函数确定性 mock，零依赖真实 Tag/RTDB)",
            "隔离模拟预览值与 MOCK 角标 (P11 画布)"
        ],
        note: "真实接入与模拟预览的发布边界：工程/画布/身份走真实子系统；演示数据由隔离 mock 驱动。发布时以真实 Tag/RTDB 适配器替换 simulateValue 即完成真实数据接入，架构边界保持不变。"
    })
    property string selectedProblemId: ""
    property var lastPageByWorkspace: ({ "project": "P01" })
    property var openTabs: ["P01"]
    property bool problemsVisible: true

    readonly property var workspaceCatalog: [
        {
            id: "project",
            label: "项目",
            shortLabel: "项",
            pages: [
                { id: "P01", title: "启动与项目选择", state: "empty" },
                { id: "P02", title: "新建工程向导", state: "blocked" },
                { id: "P03", title: "工程导入与迁移", state: "blocked" },
                { id: "P04", title: "项目驾驶舱", state: "empty" },
                { id: "P05", title: "工程结构与导航配置", state: "blocked" },
                { id: "P06", title: "项目设置", state: "read-only" }
            ]
        },
        {
            id: "model",
            label: "模型",
            shortLabel: "模",
            pages: [
                { id: "P07", title: "模型定义编辑器", state: "active" },
                { id: "P08", title: "模型浏览器", state: "active" },
                { id: "P09", title: "模型实例与影响", state: "active" }
            ]
        },
        {
            id: "screen",
            label: "画面",
            shortLabel: "画",
            pages: [
                { id: "P10", title: "页面管理", state: "empty" },
                { id: "P11", title: "画面画布编辑器", state: "active" },
                { id: "P12", title: "组件与图元资产浏览", state: "active" }
            ]
        },
        {
            id: "data",
            label: "数据",
            shortLabel: "数",
            pages: [
                { id: "P13", title: "数据源管理", state: "blocked" },
                { id: "P14", title: "Tag 与点位映射", state: "blocked" }
            ]
        },
        {
            id: "logic",
            label: "逻辑",
            shortLabel: "逻",
            pages: [
                { id: "P15", title: "Binding 编辑器", state: "active" },
                { id: "P16", title: "逻辑与动作编辑器", state: "active" }
            ]
        },
        {
            id: "run",
            label: "运行配置",
            shortLabel: "运",
            pages: [
                { id: "P17", title: "告警规则编辑器", state: "blocked" },
                { id: "P18", title: "历史策略与趋势编辑器", state: "blocked" },
                { id: "P19", title: "校验与问题中心", state: "empty" },
                { id: "P20", title: "预览与仿真", state: "disabled" },
                { id: "P21", title: "在线诊断", state: "read-only" }
            ]
        },
        {
            id: "publish",
            label: "发布",
            shortLabel: "发",
            pages: [
                { id: "P22", title: "部署目标与发布配置", state: "blocked" },
                { id: "P23", title: "构建、发布与证据", state: "disabled" }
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

    function activatePage(pageId) {
        const page = pageById(pageId)
        if (!page)
            return false

        const workspaceId = workspaceIdForPage(pageId)
        const nextLastPages = Object.assign({}, lastPageByWorkspace)

        // 页签路由可直接跳到其它工作区的页面。跳转前必须先记录被离开工作区的
        // 当前页，否则该工作区的上下文会退回到过期的历史页。
        if (activeWorkspaceId.length > 0 && activePageId.length > 0)
            nextLastPages[activeWorkspaceId] = activePageId

        if (workspaceId.length > 0)
            activeWorkspaceId = workspaceId
        activePageId = pageId

        nextLastPages[activeWorkspaceId] = pageId
        lastPageByWorkspace = nextLastPages

        // #1177 P0-B #5：离开画布页（进入其它页）时清空载入守卫，使再次进入 P11 时
        // 重新从 .hy 载入，避免页面切换销毁/重建画布实例后残留空画布。
        if (pageId !== "P11") root._canvasLoadedProjectId = ""

        // #1177 闭环：进入画布时按需从 .hy 恢复几何/绑定（仅工程身份变化时），实现重开核对。
        if (pageId === "P11") Qt.callLater(root.ensureCanvasLoaded)

        // #1177 模型创作 UI 打磨：离开 P11 时清除跳转高亮/删除线索（进入 P11 时保留，供画布处理）。
        if (pageId !== "P11") {
            root.pendingHighlightType = ""
            root.pendingHighlightWidgetId = ""
            root.pendingDeleteType = ""
        }

        if (openTabs.indexOf(pageId) === -1)
            openTabs = openTabs.concat([pageId])
        return true
    }

    header: Rectangle {
        implicitHeight: 56
        color: HyTokens.surfacePanel
        border.color: HyTokens.borderSubtle
        border.width: HyTokens.borderWidthDefault

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: HyTokens.spaceLg
            anchors.rightMargin: HyTokens.spaceLg
            spacing: HyTokens.spaceMd

            Image {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                source: "qrc:/apps/designer/qml/shell/logo.png"
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
            }

            ColumnLayout {
                spacing: 0

                Text {
                    text: "Huayan Designer"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.weight: HyTokens.fontWeightTitle
                }

                Text {
                    text: "模型驱动工业应用工程 IDE"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizeCaption
                }
            }

            Rectangle {
                Layout.leftMargin: HyTokens.spaceMd
                Layout.preferredWidth: 1
                Layout.preferredHeight: 28
                color: HyTokens.borderSubtle
            }

            Text {
                Layout.fillWidth: true
                text: (root.currentProject && root.currentProject.name) ? root.currentProject.name : "未打开工程"
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeBody
            }

            // #1177 U4：清晰标识隔离模拟预览边界（Prototype/Mock vs Real），避免把原型误当真实运行。
            // 角标本身即开关：点击在「模拟预览」与「真实接入」间切换，并驱动画布（P11）预览态。
            Rectangle {
                Layout.leftMargin: HyTokens.spaceMd
                radius: 12
                Layout.preferredHeight: 22
                width: modeLabel.width + 18
                color: root.simulationPreviewEnabled ? "#3a2a00" : "#06231a"
                border.color: root.simulationPreviewEnabled ? "#ff9f43" : "#1ec98b"
                border.width: 1

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.simulationPreviewEnabled = !root.simulationPreviewEnabled
                }

                Text {
                    id: modeLabel
                    anchors.centerIn: parent
                    text: root.simulationPreviewEnabled ? "模拟预览 · PROTOTYPE MOCK" : "真实模式 · 数据源未连接"
                    color: root.simulationPreviewEnabled ? "#ffd28a" : "#9af0cf"
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }

            Repeater {
                model: ["新建", "打开", "保存", "校验", "预览", "发布"]

                delegate: HyToolButton {
                    required property string modelData
                    text: modelData
                    enabled: true
                    onClicked: {
                        switch (modelData) {
                        case "新建": root.activatePage("P02"); break
                        case "打开": root.activatePage("P01"); break
                        case "保存": root.saveActivePage(); break
                        case "校验": root.activatePage("P19"); root.runValidation(); break
                        case "预览": root.activatePage("P20"); break
                        case "发布": root.activatePage("P22"); break
                        }
                    }
                }
            }
        }
    }

    footer: Rectangle {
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
                text: "离线"
                color: HyTokens.stateOffline
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                font.weight: HyTokens.fontWeightControl
            }

            Text {
                text: root.activeWorkspace.label + " / " + root.activePageId
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
            }

            Text {
                Layout.fillWidth: true
                text: (root.currentProject && root.currentProject.name) ? (root.currentProject.name + " · 工程会话已加载") : "未打开工程 · 等待选择"
                color: HyTokens.textDisabled
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                text: "1920 × 1080"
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
            Layout.preferredWidth: root.activityBarWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                anchors.topMargin: HyTokens.spaceSm
                anchors.bottomMargin: HyTokens.spaceSm
                spacing: HyTokens.spaceSm

                Repeater {
                    model: root.workspaceCatalog

                    delegate: Item {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 56

                        Rectangle {
                            id: activityButton
                            anchors.centerIn: parent
                            width: 56
                            height: 48
                            radius: HyTokens.radiusMd
                            color: root.activeWorkspaceId === parent.modelData.id
                                   ? HyTokens.selectionBackground
                                   : activityHover.hovered
                                     ? HyTokens.surfacePanelAlt
                                     : "transparent"
                            border.color: root.activeWorkspaceId === parent.modelData.id
                                          ? HyTokens.brandPrimary
                                          : "transparent"
                            border.width: HyTokens.borderWidthDefault

                            // 工作区矢量图标
                            Shape {
                                anchors.centerIn: parent
                                width: 24
                                height: 24
                                layer.enabled: true
                                layer.samples: 4
                                asynchronous: true

                                ShapePath {
                                    strokeColor: root.activeWorkspaceId === activityButton.parent.modelData.id
                                                 ? HyTokens.brandPrimary
                                                 : HyTokens.textSecondary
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

                            TapHandler {
                                onTapped: root.activateWorkspace(activityButton.parent.modelData.id)
                            }

                            HoverHandler { id: activityHover }
                        }

                        ToolTip.visible: activityHover.hovered
                        ToolTip.text: modelData.label
                        ToolTip.delay: 500
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle {
            Layout.preferredWidth: root.contextTreeWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 48
                    color: HyTokens.surfacePanel

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: HyTokens.spaceLg
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.activeWorkspace.label
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizePanelTitle
                        font.weight: HyTokens.fontWeightTitle
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: HyTokens.borderSubtle
                }

                ListView {
                    id: pageList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: root.activePages
                    currentIndex: {
                        for (let i = 0; i < root.activePages.length; ++i) {
                            if (root.activePages[i].id === root.activePageId)
                                return i
                        }
                        return -1
                    }

                    delegate: HyListItemDelegate {
                        required property var modelData
                        width: pageList.width
                        text: modelData.id + "  " + modelData.title
                        selected: modelData.id === root.activePageId
                        onClicked: root.activatePage(modelData.id)
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: HyTokens.controlHeightLg
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: HyTokens.borderWidthDefault

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Repeater {
                        model: root.openTabs

                        delegate: HyTabItem {
                            required property string modelData
                            text: {
                                const page = root.pageById(modelData)
                                return page ? modelData + " " + page.title : modelData
                            }
                            selected: modelData === root.activePageId
                            onClicked: root.activatePage(modelData)
                        }
                    }

                    Item { Layout.fillWidth: true }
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
                    case "P01": return welcomePageComponent
                    case "P02": return templateEntryPageComponent
                    case "P03": return importMigrationPageComponent
                    case "P05": return structureNavPageComponent
                    case "P04": return overviewPageComponent
                    case "P06": return projectSettingsPageComponent
                    case "P07": return modelTypeDefPageComponent
                    case "P08": return modelBrowserPageComponent
                    case "P09": return modelInstancePageComponent
                    case "P11": return canvasEditorPageComponent
                    case "P10": return pageManagerPageComponent
                    case "P12": return componentLibraryPageComponent
                    case "P13": return dataSourcePageComponent
                    case "P14": return pointImportPageComponent
                    case "P15":
                    case "P16": return bindingsActionsPageComponent
                    case "P17": return alarmRulesPageComponent
                    case "P18": return historyTrendPageComponent
                    case "P19": return validationPageComponent
                    case "P20": return previewSimulationPageComponent
                    case "P21": return onlineDiagnosticsPageComponent
                    case "P22": return deployTargetPageComponent
                    case "P23": return buildReleasePageComponent
                    default: return placeholderPageComponent
                    }
                }
            }

            Connections {
                target: pageHost
                function onLoaded() {
                    // #1177：画布实例就绪后由其自身 ensureCanvasLoaded 完成载入（避免 callLater 早于
                    // Loader 创建实例而跳过载入）。待放置组件/套件也在 ensureCanvasLoaded（载入之后）注入。
                    if (root.activePageId === "P11" && pageHost.item
                            && typeof pageHost.item.loadCanvasLayout === "function") {
                        root.ensureCanvasLoaded()
                    }
                    // #1177：同步隔离模拟预览开关给画布。
                    if (pageHost.item && ("simulationPreviewEnabled" in pageHost.item)) {
                        pageHost.item.simulationPreviewEnabled = root.simulationPreviewEnabled
                    }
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

            Component {
                id: welcomePageComponent
                DesignerComponents.DesignerWelcomePage {
                    anchors.fill: parent
                    currentProjectName: root.currentProject.name || ""
                    recentProjects: root.realRecentProjects
                    prototypeMode: true
                    publishBoundary: root.publishBoundary
                    // P01 四类入口接线（#2991 走查：原信号未接=死链接）：
                    // 新建→P02 向导；打开/导入→P03；样例→P02（模板入口）；
                    // 继续开发（最近工程）→P04 驾驶舱；运行→P20 预览仿真。
                    // #1177 闭环：四类入口均须用户显式确认，禁止自动选取/创建工程。
                    onNewProjectRequested: root.activatePage("P02")
                    onOpenProjectRequested: root.requestOpenProjectFile()   // 标准文件对话框显式选择 .hy
                    onOpenSampleRequested: root.openBundledSample()
                    onOpenRecentRequested: root.openProjectAt(filePath)     // 载入用户选中的最近工程
                    onRunProjectRequested: root.activatePage("P20")
                }
            }

            Component {
                id: overviewPageComponent
                DesignerComponents.DesignerOverviewPage {
                    anchors.fill: parent
                    // 驾驶舱"回到欢迎页"→ 壳层路由 P01(工作区切换只改视图上下文)。
                    onBackToWelcomeRequested: root.activatePage("P01")
                }
            }

            Component {
                id: deviceModelPageComponent
                DesignerComponents.DesignerDeviceModelPrototype { anchors.fill: parent }
            }

            // #1177 模型创作 UI：合并「规范资产目录（B 接入）+ 本工程用户定义可复用类型」
            // 为单一组件源，使 P07 定义的类型也进入 P12 库并可拖拽实例化（继承类型默认）。

            Component {
                id: modelTypeDefPageComponent
                Workspaces.HyP07ModelTypeDefinitions { anchors.fill: parent; shellRoot: root }
            }

            Component {
                id: modelBrowserPageComponent
                Workspaces.HyP08ReusableCatalog { anchors.fill: parent; shellRoot: root }
            }

            Component {
                id: modelInstancePageComponent
                Workspaces.HyP09InstanceWhereUsed { anchors.fill: parent; shellRoot: root }
            }

            Component {
                id: componentLibraryPageComponent
                DesignerComponents.ComponentLibraryPanel {
                    anchors.fill: parent
                    // #1177 阶段 B + 模型创作：P12 库 = 规范资产目录 ∪ 本工程用户定义可复用类型。
                    // userCatalogVersion 变化（保存/删除类型）即重算合并数组，使 P07 新类型即时入册。
                    assetComponents: {
                        root.userCatalogVersion  // 依赖：用户类型变化时触发重算
                        const builtin = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.assetCatalog)
                            ? (projectDocumentController.assetCatalog().components || [])
                            : []
                        const user = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.userComponentCatalog)
                            ? (projectDocumentController.userComponentCatalog().components || [])
                            : []
                        return builtin.concat(user)
                    }
                    assetKits: (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.assetCatalog)
                        ? (projectDocumentController.assetCatalog().kits || [])
                        : []
                    // 双击组件 → 进入画面编辑器（P11）并真实把该组件放到画布本地模型：
                    // 记录待放置组件名与资产信息，跳转 P11，pageHost.onLoaded 后由 P11.addCanvasWidget 注入。
                    onDoubleClicked: function(widgetType, displayName, widgetInfo) {
                        root.insertSharedWidget(widgetType, displayName, widgetInfo)
                    }
                    // 双击套件 → 进入 P11 并整组展开为资产组件（addCanvasKit）。
                    onKitDoubleClicked: function(kitInfo) {
                        root.insertSharedKit(kitInfo)
                    }
                }
            }

            Component {
                id: dataSourcePageComponent
                Workspaces.HyP13DataSourcePage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                }
            }

            Component {
                id: importMigrationPageComponent
                Workspaces.HyP03ImportMigrationPage { anchors.fill: parent }
            }

            Component {
                id: structureNavPageComponent
                Workspaces.HyP05StructureNavPage { anchors.fill: parent }
            }

            Component {
                id: pageManagerPageComponent
                Workspaces.HyP10PageManagerPage { anchors.fill: parent }
            }

            Component {
                id: bindingsActionsPageComponent
                DesignerComponents.DesignerBindingsActionsPanel {
                    anchors.fill: parent
                    // #1177 阶段 D：绑定编辑器经 hostShell 读写壳共享存储（objectBindings /
                    // selectedObjectId / selectedObjectBindableProperties / bindTagToSelectedObject）。
                    hostShell: root
                }
            }

            Component {
                id: templateEntryPageComponent
                DesignerComponents.DesignerTemplateEntryPanel {
                    anchors.fill: parent
                    // 模板/起始页创建请求 → 画面编辑器（P11）；selectedTemplateKeyChangedByUser 为内部编辑器通知，无需宿主。
                    onCreateTemplatePageRequested: root.requestNewProject("未命名工程")
                    onBuildOverviewStarterRequested: root.activatePage("P11")
                    onBuildVideoStarterRequested: root.activatePage("P11")
                    onBuildOverviewAssemblyRequested: root.activatePage("P11")
                    onBuildVideoAssemblyRequested: root.activatePage("P11")
                    onBuildProcessStarterRequested: root.activatePage("P11")
                    onBuildProcessAssemblyRequested: root.activatePage("P11")
                }
            }

            Component {
                id: projectSettingsPageComponent
                DesignerComponents.DesignerProjectPanel { anchors.fill: parent }
            }

            Component {
                id: canvasEditorPageComponent
                DesignerComponents.DesignerCanvasPanel {
                    anchors.fill: parent
                    // #1177 版本化模板：把壳引用注入 P11，使其能把实例快照发布到壳（供 P09 跨页阅读）。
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
                    // #1177 模型创作 UI 打磨：来自 P08/P09 的跳转高亮线索。
                    highlightedComponentType: root.pendingHighlightType
                    highlightedWidgetId: root.pendingHighlightWidgetId
                    onObjectIdentitySelected: {
                        root.selectedObjectId = objectId
                        root.selectedObjectBindableProperties = bindableProperties || []
                        root.selectedObjectLabel = label || ""
                    }
                }
            }

            Component {
                id: pointImportPageComponent
                DesignerComponents.DesignerPointImportPrototype {
                    anchors.fill: parent
                    // #1177 阶段 D：P14 经 hostShell 读写壳共享绑定存储（与 P15 一致），
                    // 并在数据/Tag 页常驻呈现跨页绑定健康度（悬空诊断）。
                    hostShell: root
                    selectedObjectId: root.selectedObjectId
                    objectBindings: root.objectBindings
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    onPointsAvailabilityChanged: root.setPointsAvailable
                }
            }

            Component {
                id: validationPageComponent
                DesignerComponents.ValidationErrorPanel {
                    anchors.fill: parent
                    controller: root
                }
            }

            Component {
                id: alarmRulesPageComponent
                Workspaces.HyP17AlarmRulesPage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                }
            }

            Component {
                id: historyTrendPageComponent
                Workspaces.HyP18HistoryTrendPage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                }
            }

            Component {
                id: previewSimulationPageComponent
                Workspaces.HyP20PreviewSimulationPage {
                    anchors.fill: parent
                    simulationPreviewEnabled: root.simulationPreviewEnabled
                    objectBindings: root.objectBindings
                    simulateValue: root.simulateValue
                    currentProject: root.currentProject
                    canvasWidgets: root.lastCanvasWidgets
                }
            }

            Component {
                id: onlineDiagnosticsPageComponent
                Workspaces.HyP21OnlineDiagnosticsPage { anchors.fill: parent }
            }

            Component {
                id: deployTargetPageComponent
                Workspaces.HyP22DeployTargetPage { anchors.fill: parent }
            }

            Component {
                id: buildReleasePageComponent
                Workspaces.HyP23BuildReleasePage { anchors.fill: parent }
            }

            Component {
                id: placeholderPageComponent
                Workspaces.HyWorkspacePage {
                    anchors.fill: parent
                    pageId: root.activePage ? root.activePage.id : "P00"
                    pageTitle: root.activePage ? root.activePage.title : "未选择页面"
                    workspaceTitle: root.activeWorkspace ? root.activeWorkspace.label : ""
                    pageState: root.activePage ? root.activePage.state : "empty"
                    description: {
                        const pid = root.activePage ? root.activePage.id : ""
                        switch (pid) {
                        case "P16":
                            return "业务逻辑引擎是 Huayan 目标能力，当前 AT-02 仅建立入口和结构壳。不代表节点编辑、校验、仿真、发布或运行执行已经实现。"
                        case "P17":
                            return "告警规则编辑器入口已建立，告警规则定义与业务逻辑引擎协作能力由后续 Atomic Task 实现。"
                        case "P18":
                            return "历史策略与趋势编辑器入口已建立，历史记录策略和趋势分析能力由后续 Atomic Task 实现。"
                        default:
                            return "该页面路由已建立，业务能力将在后续 Atomic Task 中实现。"
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: root.problemsVisible ? root.problemsHeight : 32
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

                        Text {
                            text: "0"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                        }

                        Item { Layout.fillWidth: true }

                        HyToolButton {
                            text: root.problemsVisible ? "收起" : "展开"
                            onClicked: root.problemsVisible = !root.problemsVisible
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: HyTokens.borderSubtle
                        visible: root.problemsVisible
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: HyTokens.spaceMd
                        visible: root.problemsVisible
                        text: "AT-02 仅建立问题面板容器；Schema、引用、资产和发布校验将在后续任务接入。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: root.inspectorWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: HyTokens.controlHeightLg
                    spacing: 0

                    Repeater {
                        model: [
                            { id: "properties", label: "属性" },
                            { id: "binding", label: "Binding" },
                            { id: "state", label: "状态" }
                        ]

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

                // #1177 展示闭环：检查器真正读写 P11 选中实例（文字/颜色/位置/尺寸），
                // 绑定页显示并可直接绑定模拟点位，状态页明确标注模拟数据、不暗示 REAL/LIVE。
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: root.activeInspectorTab === "properties" ? 0
                                : root.activeInspectorTab === "binding" ? 1 : 2

                    // ── 属性页 ──
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        contentWidth: availableWidth
                        ColumnLayout {
                            width: parent.width
                            spacing: HyTokens.spaceSm

                            Text {
                                Layout.fillWidth: true
                                text: {
                                    const w = root.inspectorWidget()
                                    return w ? ("选中：" + (w.label || w.id) + "  ·  " + (w.componentType || w.type || "图元"))
                                             : "在 P11 画布中点选一个图元"
                                }
                                color: HyTokens.textPrimary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizePanelTitle
                                font.weight: HyTokens.fontWeightTitle
                                wrapMode: Text.WordWrap
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: !root.inspectorWidget()
                                text: "可双击左侧组件库放置工业图元；拖动移动、滚轮缩放、此处精调数值。"
                                color: HyTokens.textSecondary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeBody
                                wrapMode: Text.WordWrap
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                visible: !!root.inspectorWidget()
                                spacing: HyTokens.spaceSm

                                Text {
                                    text: "名称 / 文字"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                TextField {
                                    id: inspectorLabelField
                                    Layout.fillWidth: true
                                    text: { const w = root.inspectorWidget(); return w ? (w.label || "") : "" }
                                    placeholderText: "图元名称"
                                    onEditingFinished: if (text.length > 0) root.applyInspectorEdit("label", text)
                                }

                                Text {
                                    text: "标题 / 数值 / 单位（工业构件可见）"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                TextField {
                                    id: inspectorTitleField
                                    Layout.fillWidth: true
                                    text: { const w = root.inspectorWidget(); return (w && w.componentProperties && w.componentProperties.title !== undefined) ? String(w.componentProperties.title) : "" }
                                    placeholderText: "标题"
                                    onEditingFinished: root.applyInspectorEdit("title", text)
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    TextField {
                                        id: inspectorValueField
                                        Layout.fillWidth: true
                                        text: { const w = root.inspectorWidget(); return (w && w.componentProperties && w.componentProperties.value !== undefined) ? String(w.componentProperties.value) : "" }
                                        placeholderText: "数值"
                                        onEditingFinished: root.applyInspectorEdit("value", text)
                                    }
                                    TextField {
                                        id: inspectorUnitField
                                        Layout.preferredWidth: 72
                                        text: { const w = root.inspectorWidget(); return (w && w.componentProperties && w.componentProperties.unit !== undefined) ? String(w.componentProperties.unit) : "" }
                                        placeholderText: "单位"
                                        onEditingFinished: root.applyInspectorEdit("unit", text)
                                    }
                                }

                                Text {
                                    text: "状态 / 配色（边框与指示灯实时变色）"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                ComboBox {
                                    id: inspectorStatusCombo
                                    Layout.fillWidth: true
                                    model: ["正常 (绿)", "预警 (黄)", "报警 (红)"]
                                    onActivated: {
                                        const status = currentIndex === 1 ? "warning" : (currentIndex === 2 ? "alarm" : "normal")
                                        root.applyInspectorEdit("status", status)
                                        root.applyInspectorEdit("fault", status === "alarm")
                                    }
                                }

                                Text {
                                    text: "颜色（画布图元填充）"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                ComboBox {
                                    id: inspectorColorCombo
                                    Layout.fillWidth: true
                                    model: ["蓝色", "绿色", "橙色", "红色", "灰色"]
                                    onActivated: {
                                        const colors = [HyTokens.borderFocus, HyTokens.stateGood,
                                                        HyTokens.stateWarning, HyTokens.stateCritical,
                                                        HyTokens.stateOffline]
                                        root.applyInspectorEdit("color", colors[currentIndex])
                                    }
                                }

                                Text {
                                    text: "位置与尺寸（像素）"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                }
                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    rowSpacing: HyTokens.spaceSm
                                    columnSpacing: HyTokens.spaceSm
                                    Repeater {
                                        model: [
                                            { key: "x", label: "X" }, { key: "y", label: "Y" },
                                            { key: "w", label: "宽" }, { key: "h", label: "高" }
                                        ]
                                        RowLayout {
                                            required property var modelData
                                            Layout.fillWidth: true
                                            Text {
                                                text: modelData.label
                                                Layout.preferredWidth: 26
                                                color: HyTokens.textSecondary
                                                font.family: HyTokens.fontFamily
                                                font.pixelSize: HyTokens.fontSizeCaption
                                            }
                                            SpinBox {
                                                Layout.fillWidth: true
                                                from: 0
                                                to: 4000
                                                editable: true
                                                value: {
                                                    const w = root.inspectorWidget()
                                                    return w ? Math.round(Number(w[modelData.key]) || 0) : 0
                                                }
                                                onValueModified: root.applyInspectorEdit(modelData.key, value)
                                            }
                                        }
                                    }
                                }
                            }
                            Item { Layout.fillHeight: true }
                        }
                    }

                    // ── Binding 页 ──
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: HyTokens.spaceLg
                        spacing: HyTokens.spaceSm
                        Text {
                            Layout.fillWidth: true
                            text: "Binding · 模拟点位"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizePanelTitle
                            font.weight: HyTokens.fontWeightTitle
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "模拟数据 · PROTOTYPE MOCK（不连接真实设备 / 非 REAL/LIVE）"
                            color: HyTokens.stateSimulated
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                            wrapMode: Text.WordWrap
                        }
                        Repeater {
                            model: root.inspectorBindings()
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                radius: HyTokens.radiusSm
                                color: HyTokens.fillReadOnly
                                border.color: HyTokens.borderSubtle
                                border.width: HyTokens.borderWidthDefault
                                Text {
                                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
                                    anchors.margins: HyTokens.spaceSm
                                    text: modelData.tp + "  ←  " + modelData.ref
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: root.inspectorBindings().length === 0
                            text: "当前对象尚无绑定。可在此直接绑定模拟点位，或到 P15 编辑。"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeBody
                            wrapMode: Text.WordWrap
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            ComboBox {
                                id: inspectorTagCombo
                                Layout.fillWidth: true
                                model: root.inspectorTags.length > 0 ? root.inspectorTags : ["pressure", "flow_rate", "motor_status"]
                            }
                            Button {
                                text: "绑定"
                                enabled: root.selectedObjectId.length > 0
                                onClicked: {
                                    root.bindTagToSelectedObject(inspectorTagCombo.currentText,
                                                                 "value", "value", undefined)
                                    root.inspectorRevision += 1
                                }
                            }
                        }
                        Button {
                            Layout.fillWidth: true
                            text: "在 P15 编辑 Binding / 解除绑定"
                            onClicked: root.activatePage("P15")
                        }
                        Item { Layout.fillHeight: true }
                    }

                    // ── 状态页 ──
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: HyTokens.spaceLg
                        spacing: HyTokens.spaceSm
                        Text {
                            Layout.fillWidth: true
                            text: "状态 · 隔离模拟投影"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizePanelTitle
                            font.weight: HyTokens.fontWeightTitle
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 40
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.color: HyTokens.stateSimulated
                            border.width: HyTokens.borderWidthDefault
                            Text {
                                anchors.centerIn: parent
                                text: "PROTOTYPE MOCK · 非真实设备"
                                color: HyTokens.stateSimulated
                                font.family: HyTokens.fontCodeFamily
                                font.pixelSize: HyTokens.fontSizeCaption
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: {
                                const w = root.inspectorWidget()
                                if (!w) return "选中图元后显示模拟预览值。"
                                const v = root.simulateValue(w.id, w.type)
                                return "对象 " + w.id + " 的模拟值：" + (v === undefined ? "--" : v)
                                      + "\n（纯函数 mock，与真实 Tag/RTDB 无关）"
                            }
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeBody
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            Layout.fillWidth: true
                            text: "打开 P20 预览与仿真"
                            onClicked: root.activatePage("P20")
                        }
                        Item { Layout.fillHeight: true }
                    }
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
                        : "当前工程有未保存的修改。是否在退出前保存？")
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
                    background: Rectangle { color: "#2563EB"; radius: 6 }
                    contentItem: Text { text: "保存"; color: "#ffffff"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.family: HyTokens.fontFamily }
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
