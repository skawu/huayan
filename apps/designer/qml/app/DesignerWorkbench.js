.pragma library

// Huayan Designer 工作台 ViewModel 的纯派生层。
// 输入全部来自 Shell 对 ProjectDocument、校验结果和当前页面上下文的只读投影；
// 这里不持有工程事实，不调用控制器，不决定领域规则。
// 所有工作台区域只消费 derive() 输出：identity / objects / lifecycle / commands / view / preview / publish。

function countBindings(objectBindings) {
    const bindings = objectBindings || {}
    let count = 0
    for (const key in bindings) {
        const value = bindings[key]
        if (value && typeof value.length === "number") count += value.length
    }
    return count
}

function lifecycle(facts) {
    const identity = facts.identity || {}
    const objects = facts.objects || {}
    const hasProject = !!identity.hasProject
    const ready = !!identity.ready
    const dirty = !!facts.dirty
    const validationRan = !!facts.validationRan
    const validationStale = !!facts.validationStale
    const errorCount = objects.errorCount || 0
    const warningCount = objects.warningCount || 0
    const hasPages = objects.pageCount > 0
    const hasBindings = objects.bindingCount > 0

    if (!hasProject) {
        return {
            id: "no-project",
            step: 0,
            stage: "未打开工程",
            summary: "当前没有工程。先新建、打开或从模板创建，再进入工程生命周期。",
            primaryLabel: "新建或打开工程",
            primaryAction: "welcome",
            tone: "muted"
        }
    }
    if (!ready) {
        return {
            id: "opening",
            step: 0,
            stage: "工程打开中",
            summary: "工程身份已出现，但编辑会话尚未就绪。请等待打开完成。",
            primaryLabel: "查看入口",
            primaryAction: "welcome",
            tone: "muted"
        }
    }
    if (dirty) {
        return {
            id: "editing-unsaved",
            step: 1,
            stage: "编辑中 · 未保存",
            summary: "工程正在编辑，当前修改尚未落盘。可校验当前草稿；保存并确认校验后再预览或发布。",
            primaryLabel: "保存工程",
            primaryAction: "save",
            tone: "warn"
        }
    }
    if (!validationRan) {
        return {
            id: "ready-unvalidated",
            step: 2,
            stage: "已保存 · 待校验",
            summary: "工程事实已保存，但尚未校验绑定、连接和点位引用。现在应运行校验。",
            primaryLabel: "运行校验",
            primaryAction: "validation",
            tone: "warn"
        }
    }
    if (validationStale) {
        return {
            id: "validation-stale",
            step: 2,
            stage: "校验已过期",
            summary: "工程在校验后又发生了变化。旧结论不能作为交付依据，请重新校验。",
            primaryLabel: "重新校验",
            primaryAction: "validation",
            tone: "warn"
        }
    }
    if (errorCount > 0) {
        return {
            id: "validation-blocked",
            step: 2,
            stage: "校验阻断",
            summary: "存在 " + errorCount + " 项阻断问题。先定位并修复工程问题，再进入预览或发布。",
            primaryLabel: "定位并修复问题",
            primaryAction: "validation",
            tone: "bad"
        }
    }
    if (!hasPages) {
        return {
            id: "no-preview-page",
            step: 2,
            stage: "校验通过 · 缺画面",
            summary: "工程校验通过，但没有可预览画面。请先建立画面页并放置组件。",
            primaryLabel: "进入画面编辑",
            primaryAction: "canvas",
            tone: "warn"
        }
    }
    if (!hasBindings) {
        return {
            id: "no-preview-binding",
            step: 2,
            stage: "校验通过 · 缺绑定",
            summary: "工程校验通过，但没有任何对象绑定，隔离模拟没有运行数据。请先配置绑定。",
            primaryLabel: "配置数据与绑定",
            primaryAction: "bindings",
            tone: "warn"
        }
    }
    if (warningCount > 0) {
        return {
            id: "validated-with-warnings",
            step: 3,
            stage: "校验通过 · 含警告",
            summary: "工程可进入隔离模拟；同时有 " + warningCount + " 项警告，交付前应确认。",
            primaryLabel: "模拟预览",
            primaryAction: "preview",
            tone: "warn"
        }
    }
    return {
        id: "validated",
        step: 3,
        stage: "校验通过 · 可交付评审",
        summary: "工程已保存并通过校验。下一步用隔离模拟确认体验，再进入发布评审。",
        primaryLabel: "模拟预览",
        primaryAction: "preview",
        tone: "ok"
    }
}

// 界面单元契约：把「哪些单元全局不变、哪些随工程/工作区/选择变化」写成可测试事实。
// 这是 Shell 布局的唯一可见性依据；页面不再根据 activePageId 自行拼装工作台外壳。
function shellUnits(facts, identity, objects, view) {
    const activePageId = String(facts.activePageId || "welcome")
    const entryPages = ["welcome", "projectNew", "project.entry"]
    const simulationPages = ["canvas", "preview", "tags", "dataSources", "bindings"]
    const entryFocus = entryPages.indexOf(activePageId) >= 0
    const projectFocus = identity.hasProject && identity.ready
    const workspaceFocus = projectFocus && !entryFocus
    const hasInspectorDomain = workspaceFocus && !!facts.editorHasInspector
    const hasSelection = !!facts.inspectorHasSelection
    const hasIssues = objects.errorCount > 0 || objects.warningCount > 0

    return {
        role: "shell-unit-contract",
        entryFocus: entryFocus,
        workspaceFocus: workspaceFocus,
        appHeader: {
            role: "global",
            visible: true,
            // 首页三模式已经承载工程入口；顶栏不再重复显示新建/打开。
            entryCommands: { role: "entry", visible: false },
            projectCommands: { role: "project", visible: workspaceFocus },
            modeBoundary: {
                role: "design-runtime-boundary",
                visible: workspaceFocus && simulationPages.indexOf(activePageId) >= 0
            }
        },
        workspaceNav: {
            // 工程导航只在有效工程编辑态占用空间；入口不保留无效的工程导航。
            role: "global-navigation",
            visible: workspaceFocus,
            interactive: workspaceFocus,
            changesWith: "activeWorkspaceId",
            workspaceCount: facts.workspaceCount >= 0 ? facts.workspaceCount : 7
        },
        contextPanel: {
            // 工程资源随真实工程工作面出现；无工程入口不显示空资源树。
            role: "global-context",
            visible: workspaceFocus,
            mode: entryFocus ? "entry" : (projectFocus ? "workspace" : "entry"),
            changesWith: "activeWorkspaceId"
        },
        editorTabs: {
            role: "project-session",
            visible: workspaceFocus,
            changesWith: "openTabs"
        },
        mainStage: {
            role: "business",
            visible: true,
            mode: entryFocus ? "entry" : (projectFocus ? "workspace" : "entry"),
            activePageId: activePageId,
            changesWith: "activePageId"
        },
        diagnostics: {
            role: "engineering-facts",
            visible: workspaceFocus,
            expanded: workspaceFocus && !!facts.problemsVisible,
            hasIssues: hasIssues,
            changesWith: "validationResults"
        },
        inspectorToggle: {
            role: "selection",
            visible: hasInspectorDomain
        },
        inspector: {
            role: "selection",
            visible: hasInspectorDomain && !!facts.inspectorExpanded && hasSelection,
            changesWith: "selectedObject"
        },
        statusBar: {
            role: "global",
            visible: true,
            showWorkspace: workspaceFocus,
            showViewport: !entryFocus
        }
    }
}

function derive(facts) {
    const f = facts || {}
    const project = f.project || {}
    const errors = f.validationErrors || []
    const warnings = f.validationWarnings || []
    const hasProject = !!String(project.name || "").length

    const identity = {
        hasProject: hasProject,
        ready: !!f.projectReady,
        projectId: String(project.projectId || ""),
        name: String(project.name || ""),
        filePath: String(f.projectFilePath || ""),
        fileName: String(f.projectFileName || "")
    }

    const objects = {
        pageCount: f.pageCount >= 0 ? f.pageCount : 0,
        elementCount: f.elementCount >= 0 ? f.elementCount : 0,
        tagCount: f.tagCount >= 0 ? f.tagCount : 0,
        // 成员表现引用与图元 Tag 绑定同属可预览关系；只用普通绑定计数会让
        // 仅挂接成员连接的工程被误判为无绑定、无法进入隔离模拟。
        bindingCount: countBindings(f.objectBindings)
            + ((f.memberPresentationRefs || []).length),
        errorCount: errors.length,
        warningCount: warnings.length
    }

    const state = {
        dirty: !!f.projectDirty,
        validationRan: !!f.validationRan,
        validationStale: !!f.validationStale,
        validationTime: String(f.validationTime || "")
    }

    const life = lifecycle({
        identity: identity,
        objects: objects,
        dirty: state.dirty,
        validationRan: state.validationRan,
        validationStale: state.validationStale
    })

    // Preview eligibility is based on its authoritative all-page input, not
    // the number of widget overlays hydrated by a previously visited canvas.
    const previewBindingCount = typeof f.previewBindingCount === "number"
        ? f.previewBindingCount : objects.bindingCount
    const previewEligible = identity.hasProject && identity.ready && !state.dirty
        && state.validationRan && !state.validationStale
        && objects.errorCount === 0 && objects.pageCount > 0 && previewBindingCount > 0

    let previewReason = ""
    if (!identity.hasProject) previewReason = "请先创建或打开工程"
    else if (!identity.ready) previewReason = "工程尚未就绪"
    else if (state.dirty) previewReason = "请先保存工程"
    else if (!state.validationRan) previewReason = "请先运行校验"
    else if (state.validationStale) previewReason = "工程已变更，请重新校验"
    else if (objects.errorCount > 0) previewReason = "存在阻断校验错误"
    else if (objects.pageCount === 0) previewReason = "工程没有可预览画面"
    else if (previewBindingCount === 0) previewReason = "工程没有对象绑定"

    // Publishing retains its existing gate; preview input is independent.
    const publishEligible = identity.hasProject && identity.ready && !state.dirty
        && state.validationRan && !state.validationStale
        && objects.errorCount === 0 && objects.pageCount > 0 && objects.bindingCount > 0

    const primaryAction = life.primaryAction
    const primaryEnabled = primaryAction === "welcome" ? true
        : primaryAction === "save" ? (identity.hasProject && identity.ready)
        : primaryAction === "validation" ? (identity.hasProject && identity.ready && !state.dirty)
        : primaryAction === "preview" ? previewEligible
        : primaryAction === "publish" ? publishEligible
        : true

    const commands = {
        canNew: true,
        canOpen: true,
        canCreateBlank: true,
        canCreateFromTemplate: true,
        canOpenRecent: true,
        canSave: identity.hasProject && identity.ready,
        canSaveAs: identity.hasProject && identity.ready,
        // 校验是只读分析，就地执行不切页，保留未落盘的检查器编辑；脏状态不阻断校验。
        canValidate: identity.hasProject && identity.ready,
        canPreview: previewEligible,
        canPublish: publishEligible,
        canReturnCurrentProject: identity.hasProject && identity.ready,
        canCloseCurrentProject: identity.hasProject && identity.ready,
        primaryAction: primaryAction,
        primaryLabel: life.primaryLabel,
        canPrimary: primaryEnabled
    }

    const shell = shellUnits(f, identity, objects, f)
    const welcomeFocus = !!f.welcomeFocus
    const view = {
        welcomeFocus: welcomeFocus,
        showProjectCommands: !welcomeFocus && identity.hasProject,
        showEditorTabs: !welcomeFocus && identity.hasProject,
        showInspectorToggle: !welcomeFocus && identity.hasProject && !!f.editorHasInspector,
        showContextTree: identity.hasProject,
        showLifecycle: identity.hasProject,
        showProblems: identity.hasProject && (objects.errorCount > 0 || objects.warningCount > 0),
        // 就绪度唯一事实：状态栏与驾驶舱 lifecycle.stage 逐字相同，各自不再另写一套措辞。
        statusText: life.stage
    }

    const preview = {
        eligible: previewEligible,
        reason: previewReason,
        revisionState: previewEligible ? "validated" : "rejected",
        revisionNote: previewEligible
            ? "当前工程工作草稿（隔离模拟投影，不连接现场设备）"
            : previewReason + "；修复后可运行隔离模拟",
        pageCount: objects.pageCount,
        elementCount: objects.elementCount,
        bindingCount: previewBindingCount
    }

    const publish = {
        eligible: publishEligible,
        reason: publishEligible ? "" : (previewReason || "工程没有对象绑定")
    }

    return {
        identity: identity,
        objects: objects,
        state: state,
        lifecycle: life,
        steps: steps({ identity: identity, objects: objects, state: state }),
        commands: commands,
        view: view,
        shell: shell,
        preview: preview,
        publish: publish
    }
}

function steps(facts) {
    const f = facts || {}
    const state = f.state || {}
    const objects = f.objects || {}
    const identity = f.identity || {}
    // 第 3 步是检查点，不是既成事实：标签必须随真实校验状态变化，
    // 否则会与 lifecycle.stage/statusText 矛盾（审计报告 P0-2：屏幕陈述未发生的事实）。
    let validationLabel = "待校验"
    if (state.validationRan && state.validationStale) validationLabel = "校验过期"
    else if (state.validationRan && (objects.errorCount || 0) > 0) validationLabel = "校验阻断"
    else if (state.validationRan) validationLabel = "校验通过"
    const entryLabel = identity.hasProject ? "工程上下文" : "入口"
    return [
        { label: entryLabel, hint: "新建 / 打开工程" },
        { label: "编辑保存", hint: "配置工程事实并落盘" },
        { label: validationLabel, hint: "确认绑定、连接与点位引用" },
        { label: "预览交付", hint: "隔离模拟后发布评审" }
    ]
}
