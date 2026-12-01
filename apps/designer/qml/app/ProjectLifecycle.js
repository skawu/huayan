.pragma library

// Huayan Designer 工程生命周期的纯派生逻辑。
// 这里不造第二份工程事实；输入全部来自 Shell 对 ProjectDocument/校验结果的只读投影。
// 输出只回答三个问题：当前有没有工程、处于哪一步、现在最该做什么。

function derive(facts) {
    const f = facts || {}
    const hasProject = !!String(f.projectName || "")
    const ready = !!f.projectReady
    const dirty = !!f.projectDirty
    const validationRan = !!f.validationRan
    const validationStale = !!f.validationStale
    const errorCount = f.errorCount >= 0 ? f.errorCount : 0
    const warningCount = f.warningCount >= 0 ? f.warningCount : 0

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
            summary: "工程正在编辑，当前修改尚未落盘。先保存，再进行校验或预览。",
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

function steps() {
    return [
        { label: "入口", hint: "新建 / 打开工程" },
        { label: "编辑保存", hint: "配置工程事实并落盘" },
        { label: "校验通过", hint: "确认绑定、连接与点位引用" },
        { label: "预览交付", hint: "隔离模拟后发布评审" }
    ]
}
