.pragma library

// 设计器项目文档装配纯函数，从 HyDesignerWindow.qml 主壳抽离（T6-1 第六刀）。
//
// #1222 F5 —— QML persisted-root 权威退役：
//   本模块**不再**是持久化文档 schema 的权威。canonical 持久化形状
//   （documentVersion / documentType / storageFormat / schemaVersion 及
//   canonical content 结构）唯一由 C++ `ProjectRepository` 的
//   path-targeted canonical seam 决定；QML 只提供 UI 侧编辑状态（页列表、
//   名称、作者、主题等），经 ordinary Save 交给该 seam 落盘。
//
//   因此 `projectDocumentModel` 只产出「UI 状态投影」，不再声明任何
//   canonical 版本/格式常量；`project.schemaVersion` 等字段一律不再由
//   QML 写入（避免与 C++ 权威产生第二份 schema 声明）。
//
// 仅保留不依赖 UI/对话框/C++ 桥接的纯逻辑：
//   - normalizeFilePath(fileUrl)        纯字符串转换
//   - collectReferencedResources(doc)   纯资源引用扫描
//   - projectDocumentModel(pageList, ctx) UI 状态投影，窗口级字段经 ctx 注入
//
// ctx 约定（projectDocumentModel）：
//   cloneData(value)
//   slugify(text)
//   normalizedProjectTags(tags)
//   currentProjectName / currentProjectDocument / currentProjectAuthor /
//   currentProjectDescription / currentProjectCreated / currentProjectModified /
//   currentProjectVersion / currentPageIndex / projectTags / targetText / themeIndex

function normalizeFilePath(fileUrl) {
    if (!fileUrl || fileUrl.toString().length === 0) {
        return ""
    }

    var text = fileUrl.toString()
    return text.indexOf("file:///") === 0 ? decodeURIComponent(text.substring(8)) : text
}

function collectReferencedResources(doc) {
    var resources = []
    var seen = {}

    function addResource(path) {
        if (!path || path.length === 0) return
        if (seen[path]) return
        seen[path] = true
        resources.push(path)
    }

    // Scan pages and their item properties for resource references
    var projectData = doc.project || doc
    var pageList = projectData.pages || []
    for (var pi = 0; pi < pageList.length; ++pi) {
        var page = pageList[pi]
        var items = page.items || []
        for (var ii = 0; ii < items.length; ++ii) {
            var item = items[ii]
            var props = item.properties || {}
            if (props.iconSource) addResource(props.iconSource)
            if (props.assetSource) addResource(props.assetSource)
        }
    }

    return resources
}

function projectDocumentModel(pageList, ctx) {
    var normalizedPages = ctx.cloneData(pageList || [])

    // #1222 R4/F5：projectId **不再**由 slugify(name) / "untitled-project" 推断
    // —— 身份是 canonical 概念，只能来自授权来源。QML 仅透传它在 canonical
    // 打开时收到的 projectId（缺失则由 C++ 授权来源建立），QML 不生成身份。
    var projectId = ""
    if (ctx.currentProjectDocument && ctx.currentProjectDocument.project
            && ctx.currentProjectDocument.project.projectId) {
        projectId = ctx.currentProjectDocument.project.projectId
    }

    var prevProject = ctx.currentProjectDocument && ctx.currentProjectDocument.project ? ctx.currentProjectDocument.project : ({})

    // #1222 Round-5 P0-A：`currentProjectDocument` 的 owning-domain 事实
    // （dataSources/alarmRules/trendConfigs）**只允许**来自当前工程的已安装
    // 会话。若当前工程尚未安装（如 New Project 之后），权威来源 `projectId`
    // 为空，此时绝不能从遗留缓存继承上一工程的 facts —— 那正是
    // 「open A -> New B -> save B」污染 A 事实的路径。
    // 因此：仅当存在当前权威 projectId 时才透传这些 facts，否则一律为空数组。
    var hasInstalledIdentity = projectId.length > 0
    var carriedAlarmRules = hasInstalledIdentity && prevProject.alarmRules ? ctx.cloneData(prevProject.alarmRules) : []
    var carriedTrendConfigs = hasInstalledIdentity && prevProject.trendConfigs ? ctx.cloneData(prevProject.trendConfigs) : []
    var carriedDataSources = hasInstalledIdentity && prevProject.dataSources ? ctx.cloneData(prevProject.dataSources) : []

    // 只产出 UI 状态投影：不含 documentVersion/documentType/storageFormat/
    // schemaVersion —— 这些 canonical 持久化形状由 C++ ProjectRepository 权威决定。
    return {
        project: {
            projectId: projectId,
            name: ctx.currentProjectName,
            author: ctx.currentProjectAuthor || "",
            description: ctx.currentProjectDescription || "",
            createdAt: ctx.currentProjectCreated || "",
            modifiedAt: ctx.currentProjectModified || "",
            version: ctx.currentProjectVersion || "1.0.0",
            entryPageId: normalizedPages.length > 0 ? normalizedPages[Math.min(ctx.currentPageIndex, normalizedPages.length - 1)].id : "page-1",
            designResolution: {
                width: 1920,
                height: 1080
            },
            tags: ctx.normalizedProjectTags(ctx.projectTags),
            pages: normalizedPages,
            alarmRules: carriedAlarmRules,
            trendConfigs: carriedTrendConfigs,
            dataSources: carriedDataSources,
            theme: {
                designerTarget: ctx.targetText,
                designerThemeIndex: ctx.themeIndex
            }
        },
        metadata: ctx.currentProjectDocument && ctx.currentProjectDocument.metadata ? ctx.cloneData(ctx.currentProjectDocument.metadata) : ({})
    }
}
