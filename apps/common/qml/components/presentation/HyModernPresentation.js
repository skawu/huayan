.pragma library

// These two identities are new read-only presentation types; never treat old
// industrial asset names or an arbitrary QML URL as their equivalent.
function identity(type, assetId) {
    const defs = [
        { type: "IndustrialMetricReadout", id: "component.industrial.metric-readout", version: "0.1.0", englishName: "Metric Readout",
          designer: "qrc:/huayan/designer/components/HyIndustrialMetricReadoutPreview.qml",
          runtime: "qrc:/apps/common/qml/components/display/HyIndustrialMetricReadout.qml" },
        { type: "IndustrialStateBadge", id: "component.industrial.state-badge", version: "0.1.0", englishName: "State Badge",
          designer: "qrc:/huayan/designer/components/HyIndustrialStateBadgePreview.qml",
          runtime: "qrc:/apps/common/qml/components/status/HyIndustrialStateBadge.qml" }
    ]
    return defs.find(d => d.type === String(type || "") || d.id === String(assetId || "")) || null
}
function definitionMatches(d, a) {
    return !!d && !!a && String(a.id || "") === d.id && String(a.type || "") === d.type
        && String(a.version || "") === d.version && String(a.designerEntryUri || "") === d.designer
        && String(a.runtimeEntryUri || "") === d.runtime
}
function designItemMatches(d, w) {
    return !!d && !!w && w.fromAssetCatalog === true && String(w.assetSource || "") === "installed"
        && String(w.assetId || "") === d.id && String(w.type || "") === d.type
        && (!w.componentType || String(w.componentType) === d.type)
        && String(w.sourceVersion || "") === d.version
        && (!w.designerEntryUri || String(w.designerEntryUri) === d.designer)
        && (!w.runtimeEntryUri || String(w.runtimeEntryUri) === d.runtime)
}
function runtimeItemMatches(d, w, meta) {
    // Runtime projection can omit sourceVersion. The new type and assetId
    // together identify the immutable renderer; an explicit wrong pin fails.
    return !!d && !!w && !!meta && String(w.type || "") === d.type
        && String(w.assetId || "") === d.id
        && (w.sourceVersion === undefined || String(w.sourceVersion) === d.version)
        && String(meta.type || "") === d.type && String(meta.runtimeEntry || "") === d.runtime.slice(5)
        && (!w.runtimeEntryUri || String(w.runtimeEntryUri) === d.runtime)
}
function safeProperties(d, props) {
    const allowed = d.type === "IndustrialMetricReadout"
        ? ["title", "unit", "appearancePalette", "value", "status", "provenance"]
        : ["label", "showLabel", "appearancePalette", "state", "provenance"]
    return !props || (typeof props === "object" && !Array.isArray(props)
        && Object.keys(props).every(key => allowed.indexOf(key) >= 0))
}
function directReadOnlyBindings(d, item) {
    const empty = value => value === undefined || value === null
        || (typeof value === "object" && Object.keys(value).length === 0)
    if (!empty(item.actions) || !empty(item.actionModels) || !empty(item.memberPresentationRefs)) return false
    const models = item.bindingModels || []
    if (typeof models.length !== "number") return false
    const allowed = d.type === "IndustrialMetricReadout" ? ["value", "status"] : ["state"]
    const seen = []
    for (const model of Array.from(models)) {
        if (!model || model.enabled === false) continue
        const target = String(model.targetProperty || "")
        if (allowed.indexOf(target) < 0 || seen.indexOf(target) >= 0
                || typeof model.sourceRef !== "string" || !model.sourceRef.trim()
                || (model.sourcePath && model.sourcePath !== "value")
                || (model.kind && model.kind !== "tag") || (model.sourceKind && model.sourceKind !== "tag")
                || (model.sourceType && model.sourceType !== "tag")
                || model.transformExpression || model.transform || model.expression
                || (model.options && Object.keys(model.options).some(key => key !== "valueType"))
                || (model.options && model.options.valueType && model.options.valueType !== (target === "value" ? "double" : "string"))) return false
        seen.push(target)
    }
    // The editor may carry its legacy projection alongside canonical models.
    // It is never a second authority: admit only exact tag/path mirrors.
    if (!empty(item.bindings)) {
        if (typeof item.bindings !== "object") return false
        const rows = typeof item.bindings.length === "number" ? Array.from(item.bindings).map(m => ({target: m && m.targetProperty, mirror: m}))
            : Object.keys(item.bindings).map(target => ({target: target, mirror: item.bindings[target]}))
        const mirrorTargets = []
        for (const row of rows) {
            const target = row.target, mirror = row.mirror
            const m = Array.from(models).find(model => model && model.enabled !== false && model.targetProperty === target)
            if (!m || mirrorTargets.indexOf(target) >= 0) return false
            mirrorTargets.push(target)
            if (typeof mirror === "string") { if (mirror !== m.sourceRef) return false }
            else if (!mirror || typeof mirror !== "object" || String(mirror.tag || mirror.sourceRef || "") !== m.sourceRef
                     || (mirror.sourcePath && mirror.sourcePath !== "value")
                     || (mirror.sourceType && mirror.sourceType !== "tag")
                     || Object.keys(mirror).some(key => ["tag", "sourceRef", "sourcePath", "sourceType", "targetProperty", "valueType"].indexOf(key) < 0)) return false
        }
    }
    return true
}
function stateChoices() {
    return [ { value: "", label: "未配置" }, { value: "normal", label: "正常 / 运行" },
        { value: "stopped", label: "停止" }, { value: "alarm", label: "告警 / 故障" },
        { value: "warning", label: "预警" }, { value: "offline", label: "离线" },
        { value: "disabled", label: "禁用" }, { value: "unknown", label: "未知状态" } ]
}
function palette(value) {
    // Authored engineering colours, with no reference to the desktop theme.
    // Every palette carries its own opaque, high-contrast text surface.
    switch (String(value)) {
    case "graphite": return { surface: "#192B39", border: "#536D80", text: "#F0F5F8", muted: "#C0D0DA",
        accent: "#7FE4EE", good: "#8CE4B9", warning: "#FFD08A", critical: "#FFADAD", neutral: "#C0D0DA" }
    case "light": return { surface: "#E9EFF2", border: "#6D8999", text: "#172E3D", muted: "#425967",
        accent: "#075C6B", good: "#146244", warning: "#795000", critical: "#A12730", neutral: "#425967" }
    case "high-contrast": return { surface: "#000000", border: "#FFFFFF", text: "#FFFFFF", muted: "#FFFFFF",
        accent: "#00E5FF", good: "#82FFAD", warning: "#FFFF00", critical: "#FF879A", neutral: "#FFFFFF" }
    default: return null
    }
}
function tone(palette, toneName) {
    if (!palette) return "#FF879A"
    return palette[toneName] || palette.neutral
}
function glyph(presentation) {
    switch (presentation.state) {
    case "normal": return "✓"
    case "alarm": case "warning": return "!"
    case "stopped": case "disabled": case "offline": return "—"
    default: return "?"
    }
}
