// Designer 领域导航意图 → 兼容路由键适配层。
// Pxx 仅作为历史兼容路由键保留在此文件；业务代码应以意图表达用户目的，
// 不再把原型页编号当作模块名、导航动作或业务状态。
var LEGACY_PAGE = {
    welcome: "P01",
    projectOverview: "P04",
    projectSettings: "P06",
    modelBrowser: "P07",
    modelDefinition: "P08",
    modelInstances: "P09",
    canvas: "P11",
    library: "P12",
    tags: "P14",
    bindings: "P15",
    validation: "P19",
    preview: "P20",
    publish: "P23"
}

function legacyPage(intent) {
    return LEGACY_PAGE[intent] || ""
}

function intentForLegacyPage(pageId) {
    for (const name in LEGACY_PAGE) {
        if (LEGACY_PAGE[name] === String(pageId)) return name
    }
    return ""
}

function resolve(intent, context) {
    const ctx = context || {}
    switch (String(intent || "")) {
    case "project.entry":
        return { pageId: LEGACY_PAGE.welcome }
    case "project.new":
        return { pageId: LEGACY_PAGE.welcome }
    case "project.overview":
        return { pageId: LEGACY_PAGE.projectOverview }
    case "project.settings":
        return { pageId: LEGACY_PAGE.projectSettings }
    case "model.browser":
        return { pageId: LEGACY_PAGE.modelBrowser }
    case "model.definition":
        return { pageId: LEGACY_PAGE.modelDefinition }
    case "model.instances":
        return { pageId: LEGACY_PAGE.modelInstances }
    case "component.library":
        return { pageId: LEGACY_PAGE.library }
    case "screen.canvas":
        return {
            pageId: LEGACY_PAGE.canvas,
            screenId: ctx.screenId ? String(ctx.screenId) : ""
        }
    case "model.instance.locate":
        return {
            pageId: LEGACY_PAGE.canvas,
            screenId: ctx.screenId ? String(ctx.screenId) : "",
            widgetId: ctx.widgetId ? String(ctx.widgetId) : "",
            inspectorTab: ctx.inspectorTab ? String(ctx.inspectorTab) : "properties"
        }
    case "tags":
        return { pageId: LEGACY_PAGE.tags }
    case "bindings":
        return {
            pageId: LEGACY_PAGE.bindings,
            widgetId: ctx.widgetId ? String(ctx.widgetId) : ""
        }
    case "validation":
        return { pageId: LEGACY_PAGE.validation }
    case "validation.run":
        return { pageId: LEGACY_PAGE.validation }
    case "preview":
        return { pageId: LEGACY_PAGE.preview }
    case "publish":
        return { pageId: LEGACY_PAGE.publish }
    case "validation.issue":
        if (ctx.pageId && ctx.objectId) {
            return {
                pageId: LEGACY_PAGE.canvas,
                screenId: String(ctx.pageId),
                widgetId: String(ctx.objectId),
                inspectorTab: "binding"
            }
        }
        return {
            pageId: ctx.targetPageId ? String(ctx.targetPageId) : LEGACY_PAGE.validation,
            widgetId: ctx.objectId ? String(ctx.objectId) : ""
        }
    case "workContext.restore": {
        const restoredIntent = ctx.intent || intentForLegacyPage(ctx.legacyPageId || ctx.pageId || "")
        if (!restoredIntent) return null
        const target = resolve(restoredIntent, ctx)
        if (!target) return null
        target.restoredIntent = restoredIntent
        return target
    }
    default:
        return null
    }
}
