.pragma library

// 设计器项目文档序列化纯函数，从 HyDesignerWindow.qml 主壳抽离（T6-1 第六刀）。
// 仅保留不依赖 UI/对话框/C++ 桥接的纯逻辑：
//   - normalizeFilePath(fileUrl)        纯字符串转换
//   - collectReferencedResources(doc)   纯资源引用扫描
//   - projectDocumentModel(pageList, ctx) 文档装配，窗口级字段经 ctx 注入，保持模块无状态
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
    var projectId = ctx.slugify(ctx.currentProjectName)
    if (projectId.length === 0) {
        projectId = "untitled-project"
    }

    var prevProject = ctx.currentProjectDocument && ctx.currentProjectDocument.project ? ctx.currentProjectDocument.project : ({})

    return {
        documentVersion: "1.0.0",
        documentType: "huayan-project",
        storageFormat: "json",
        project: {
            schemaVersion: "1.0.0",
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
            alarmRules: prevProject.alarmRules ? ctx.cloneData(prevProject.alarmRules) : [],
            trendConfigs: prevProject.trendConfigs ? ctx.cloneData(prevProject.trendConfigs) : [],
            dataSources: prevProject.dataSources ? ctx.cloneData(prevProject.dataSources) : [],
            theme: {
                designerTarget: ctx.targetText,
                designerThemeIndex: ctx.themeIndex
            }
        },
        metadata: ctx.currentProjectDocument && ctx.currentProjectDocument.metadata ? ctx.cloneData(ctx.currentProjectDocument.metadata) : ({})
    }
}
