import QtQuick
import "DesignerLogic.js" as Logic
import "DesignerProjectIO.js" as ProjectIO

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: driverRoot

    // ── 生产 JS 模块（真实文件）──
    property var logic: Logic
    property var projectIO: ProjectIO

    // ── 会话状态槽位（与 HyDesignerWindow.qml 同名同义）──
    property var currentProjectDocument: ({})
    property var canonicalContentCache: ({})
    property string currentProjectId: ""
    property string currentProjectFile: ""
    property string currentProjectName: "Untitled Project"
    property string currentProjectAuthor: ""
    property string currentProjectVersion: "0.1.0"
    property string currentProjectDescription: ""
    property string currentProjectCreated: ""
    property string currentProjectModified: ""
    property bool projectDirty: false
    property int currentPageIndex: 0
    property var projectTags: []
    property int selectedProjectTagIndex: -1
    property string selectedTemplateKey: "overview"
    property var pages: []
    property int themeIndex: 0
    property string statusMessage: ""
    property var selectedItem: null
    property int nextComponentIndex: 1
    property string pendingMigrationPath: ""

    // 副作用观测
    property bool newProjectDialogOpened: false
    property bool messageDialogOpened: false
    property string messageDialogText: ""
    property string obsError: ""

    // ── 真实生产依赖的窗口成员桩 ──
    // canvas 层：模拟「空画布」（children 为空数组，避免真实 item 树）。
    property var canvasItemsLayerRef: QtObject {
        property var children: []
    }
    property var layerModel: QtObject {
        property int count: 0
        function clear() {}
        function append(o) {}
        function get(i) { return null }
    }
    property var pageModel: QtObject {
        property int count: 0
        function clear() {}
        function append(o) {}
        function get(i) { return null }
    }
    property var libraryModel: QtObject {
        property int count: 0
        function clear() {}
        function append(o) {}
        function get(i) { return null }
    }
    property var assetModel: QtObject {
        property int count: 0
        function clear() {}
        function append(o) {}
        function get(i) { return null }
    }
    property var canvasViewportRef: QtObject {
        property real width: 1600
        property real height: 900
    }
    property var canvasDropZoneRef: QtObject {
        property real width: 1920
        property real height: 1080
    }
    property var projectDocumentControllerRef: null

    // 对话框桩：记录 open() 调用而非真正弹窗
    property var newProjectDialog: QtObject {
        function open() { driverRoot.newProjectDialogOpened = true }
    }
    property var messageDialog: QtObject {
        property string text: ""
        function open() { driverRoot.messageDialogOpened = true }
    }
    property var saveProjectDialog: QtObject {
        function open() {}
    }
    property var migrationDialog: QtObject {
        property string text: ""
        function open() {}
    }

    // targetComboBox 桩：支持 find()/currentIndex
    property var targetComboBox: QtObject {
        property int currentIndex: -1
        property var _items: ["Designer"]
        function find(value) {
            for (var i = 0; i < _items.length; ++i) {
                if (_items[i] === value) return i
            }
            return -1
        }
    }

    // ── 生产函数依赖的窗口级方法 ──
    function syncPageModel() {}
    function resetCanvasViewport() {}
    function fitCanvasToViewport() {}
    function loadComponents(components) { return components }
    function rebuildLibraryModel() {}
    function rebuildAssetModel() {}
    function saveCurrentPageState() {
        // 复用真实 JS 实现：把画布快照写回 pages（此驱动下画布为空，仅同步文档）
        Logic.init(this, null, null, null, projectIO, null, null, null)
        try {
            Logic.saveCurrentPageState()
        } catch (e) {
            obsError = String(e)
        }
    }
    function cloneData(value) {
        if (value === undefined || value === null) return value
        return JSON.parse(JSON.stringify(value))
    }
    function normalizedProjectTags(tags) { return tags || [] }
    function slugify(text) { return String(text || "") }
    function metadataDisplayLabel(n) { return String(n) }
    function metadataFieldLabel(n) { return String(n) }
    function metadataBindableValueType(m, p) { return "" }
    function deriveBindingModels(a, b, c) { return b || [] }
    function deriveActionModels(a, b, c) { return b || [] }
    function rebuildBindingsFromModels(a, b) { return b || {} }
    function rebuildActionsFromModels(a, b) { return b || {} }
    function resolveComponentMetadata(kind) { return null }
    function widgetDisplayLabel(d, f) { return f }
    function setWidgetDisplayLabel(d, l) {}
    function initializeBindingActionInspectorState() {}
    function normalizeZOrder() {}
    function selectCanvasItem(i, m) {}
    function makeDefaultPage(index, templateKey) {
        return { id: "page-" + (index + 1), title: "Page " + (index + 1),
                 templateType: templateKey || "overview", items: [] }
    }
    function templateStarterItems(k) { return [] }
    function metadataBindablePropertyNames(m) { return [] }
    function templateMeta(templateKey) {
        return { key: templateKey || "overview",
                 shortLabel: "Page", background: tokens.colorBgBase }
    }
    function templateLabel(templateKey) { return String(templateKey || "overview") }
    function kindDefaultSize(kind) { return { width: 140, height: 92 } }
    function kindDefaultIconFile(kind) { return "" }
    function kindUsesWidgetFactory(kind) { return false }
    function assetRelativePath(f) { return String(f || "") }
    function assetUrl(f) { return String(f || "") }
    function parseWholeNumber(t, f) { var n = parseInt(t); return isNaN(n) ? f : n }

    // 与 HyDesignerWindow.qml 的 projectDocumentContext() 同义（真实生产装配上下文）。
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
            targetText: "",
            themeIndex: themeIndex
        }
    }

    // ── 观测属性 ──
    property string obsProjectId: ""
    property string obsProjectFile: ""
    property int obsThemeIndex: -1
    property bool obsCanonicalCacheEmpty: true
    property bool obsDocumentEmpty: true
    property string obsBuiltDocJson: ""
    property string obsProjectModelJson: ""
    property bool obsNewProjectDialogOpened: false
    property int obsPageCount: 0

    function _sync() {
        obsProjectId = currentProjectId
        obsProjectFile = currentProjectFile
        obsThemeIndex = themeIndex
        obsCanonicalCacheEmpty = !canonicalContentCache
            || Object.keys(canonicalContentCache).length === 0
        obsDocumentEmpty = !currentProjectDocument
            || Object.keys(currentProjectDocument).length === 0
        obsNewProjectDialogOpened = newProjectDialogOpened
        obsPageCount = (pages || []).length
    }

    function _initLogic() {
        Logic.init(this, null, null, null, projectIO, null, null, null)
    }

    /// 安装一个 canonical 会话（真实生产安装器）。
    function installCanonical(path, document) {
        newProjectDialogOpened = false
        _initLogic()
        try {
            Logic.installCanonicalProjectSession(path, document)
        } catch (e) {
            obsError = String(e) + " | " + (e && e.stack ? e.stack : "")
        }
        _sync()
    }

    /// New Project 用户动作（真实生产处理器）。
    function newProject(name) {
        _initLogic()
        try {
            Logic.applyNewProjectCreated(this, name, "tester", "desc", "1.0.0", "overview")
        } catch (e) {
            obsError = String(e)
        }
        _sync()
    }

    /// 真实保存文档装配。
    function buildDocument() {
        _initLogic()
        try {
            var doc = Logic.buildProjectDocument()
            obsBuiltDocJson = JSON.stringify(doc)
        } catch (e) {
            obsError = String(e) + " | " + (e && e.stack ? e.stack : "")
        }
        _sync()
        return obsBuiltDocJson
    }

    /// 真实 UI 状态投影。
    function projectModel() {
        try {
            var ctx = {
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
                targetText: "",
                themeIndex: themeIndex
            }
            var model = projectIO.projectDocumentModel(pages, ctx)
            obsProjectModelJson = JSON.stringify(model)
            return obsProjectModelJson
        } catch (e) {
            obsError = "projectModel: " + String(e)
                + " | " + (e && e.stack ? e.stack : "")
            return ""
        }
    }

    /// 纯会话清除（真实生产函数）。
    function clearSession() {
        _initLogic()
        try {
            Logic.clearProjectSession()
        } catch (e) {
            obsError = String(e)
        }
        _sync()
    }
}
