// Designer 正式语义路由表。
// P01–P23 只是历史原型图编号：本文件是唯一允许出现旧编号的地方，且仅用于
// 读取历史持久化/外部入参（见 LEGACY_PAGE_ALIASES 与 normalizePageId）。
// 业务层、页面注册表、导航、状态判断只使用下方语义 PAGES 键；不再写旧编号。
var PAGES = {
    welcome: "welcome",
    projectNew: "projectNew",
    projectImport: "projectImport",
    projectOverview: "projectOverview",
    projectStructure: "projectStructure",
    projectSettings: "projectSettings",
    modelBrowser: "modelBrowser",
    modelDefinition: "modelDefinition",
    modelInstances: "modelInstances",
    pageManager: "pageManager",
    canvas: "canvas",
    library: "library",
    dataSources: "dataSources",
    tags: "tags",
    bindings: "bindings",
    actionEditor: "actionEditor",
    alarmRules: "alarmRules",
    historyTrend: "historyTrend",
    validation: "validation",
    preview: "preview",
    diagnostics: "diagnostics",
    deployTarget: "deployTarget",
    publish: "publish"
}

// 唯一旧值读取兼容：历史 QSettings byProject / CLI --open-page。
// 仅把旧编号翻译成语义键；任何写入路径只写语义键。
var LEGACY_PAGE_ALIASES = {
    P01: "welcome", P02: "projectNew", P03: "projectImport",
    P04: "projectOverview", P05: "projectStructure", P06: "projectSettings",
    P07: "modelBrowser", P08: "modelDefinition", P09: "modelInstances",
    P10: "pageManager", P11: "canvas", P12: "library",
    P13: "dataSources", P14: "tags", P15: "bindings", P16: "actionEditor",
    P17: "alarmRules", P18: "historyTrend", P19: "validation", P20: "preview",
    P21: "diagnostics", P22: "deployTarget", P23: "publish"
}

function normalizePageId(value) {
    const key = String(value || "")
    return LEGACY_PAGE_ALIASES[key] || key
}

function resolve(intent, context) {
    const ctx = context || {}
    switch (String(intent || "")) {
    case "project.entry":
        return { pageId: PAGES.welcome }
    case "project.new":
        return { pageId: PAGES.projectNew }
    case "project.overview":
        return { pageId: PAGES.projectOverview }
    case "project.settings":
        return { pageId: PAGES.projectSettings }
    case "model.browser":
        return { pageId: PAGES.modelBrowser }
    case "model.definition":
        return { pageId: PAGES.modelDefinition }
    case "model.instances":
        return { pageId: PAGES.modelInstances }
    case "component.library":
        return { pageId: PAGES.library, libraryMode: ctx.libraryMode ? String(ctx.libraryMode) : "browse" }
    case "screen.presentationDefinition":
        return { pageId: PAGES.library, libraryMode: "presentationDefinition" }
    case "screen.presentationInstances":
        return { pageId: PAGES.library, libraryMode: "presentationInstances" }
    case "screen.manage":
        return { pageId: PAGES.pageManager }
    case "screen.canvas":
        return {
            pageId: PAGES.canvas,
            screenId: ctx.screenId ? String(ctx.screenId) : ""
        }
    case "model.instance.locate":
        return {
            pageId: PAGES.canvas,
            screenId: ctx.screenId ? String(ctx.screenId) : "",
            widgetId: ctx.widgetId ? String(ctx.widgetId) : "",
            inspectorTab: ctx.inspectorTab ? String(ctx.inspectorTab) : "properties"
        }
    case "model.instance.open":
        return {
            pageId: PAGES.modelInstances,
            kind: "industrialObject",
            objectId: ctx.objectId ? String(ctx.objectId) : "",
            title: ctx.title ? String(ctx.title) : "",
            section: "objectInstance"
        }
    case "data.connection.locate":
        return {
            pageId: PAGES.dataSources,
            kind: "connection",
            objectId: ctx.objectId ? String(ctx.objectId) : "",
            parentId: ctx.parentId ? String(ctx.parentId) : ""
        }
    case "data.connection.new":
        return {
            pageId: PAGES.dataSources,
            newConnection: true,
            parentId: ctx.objectId ? String(ctx.objectId) : "",
            applicationId: ctx.applicationId ? String(ctx.applicationId) : ""
        }
    case "data.sources":
        return { pageId: PAGES.dataSources }
    case "data.points":
    case "tags":
        return { pageId: PAGES.tags }
    case "bindings":
        return {
            pageId: PAGES.bindings,
            widgetId: ctx.widgetId ? String(ctx.widgetId) : ""
        }
    case "validation":
    case "validation.run":
        return { pageId: PAGES.validation }
    case "preview":
        return { pageId: PAGES.preview }
    case "publish":
        return { pageId: PAGES.publish }
    case "validation.issue":
        if (ctx.targetKind === "connection" && ctx.targetId && ctx.targetParentId) {
            return {
                pageId: PAGES.dataSources,
                kind: "connection",
                objectId: String(ctx.targetId),
                parentId: String(ctx.targetParentId),
                title: "成员连接",
                focusOnly: true
            }
        }
        if (ctx.targetKind === "point" && ctx.targetId) {
            return { pageId: PAGES.tags, kind: "point",
                     objectId: String(ctx.targetId), focusOnly: true }
        }
        if (ctx.pageId && ctx.objectId) {
            return {
                pageId: PAGES.canvas,
                screenId: String(ctx.pageId),
                widgetId: String(ctx.objectId),
                inspectorTab: "binding"
            }
        }
        return {
            pageId: ctx.targetPageId ? normalizePageId(ctx.targetPageId) : PAGES.validation,
            widgetId: ctx.objectId ? String(ctx.objectId) : ""
        }
    case "workContext.restore": {
        // 旧设置 legacyPageId 仅在此读取一次并归一化为语义键；今后只写语义键。
        const restoredIntent = ctx.intent || ""
        const route = normalizePageId(ctx.routeId || ctx.legacyPageId || ctx.pageId || "")
        const target = restoredIntent ? resolve(restoredIntent, ctx)
            : (route ? { pageId: route, screenId: ctx.screenId || "", widgetId: ctx.widgetId || "" } : null)
        if (!target) return null
        target.restoredIntent = restoredIntent || route
        return target
    }
    default:
        return null
    }
}
