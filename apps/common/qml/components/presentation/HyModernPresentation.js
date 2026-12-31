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
function own(value, key) { return Object.prototype.hasOwnProperty.call(value,key) }
function sequence(value) {
    return value && (Array.isArray(value) || (typeof value.map === "function" && typeof value.slice === "function"))
        && Number.isSafeInteger(value.length) && value.length >= 0
}
// The legacy shell may read the new document, but a reversible session lock
// prevents old projection/save paths from rewriting it after an in-memory deletion.
function legacySessionLock(project, generation, priorGeneration) {
    const modern = sequence(project && project.pages) && Array.from(project.pages).some(page =>
        sequence(page && page.items) && Array.from(page.items).some(item =>
            item && identity(item.type || item.componentType, item.assetId)))
    return {locked: !!modern || (priorGeneration !== null && priorGeneration === generation),
            generation: modern ? generation : priorGeneration}
}
function safeProperties(d, props) {
    if (props === undefined || props === null) return true
    const metric = d.type === "IndustrialMetricReadout"
    const allowed = metric ? ["title","unit","appearancePalette","value","status","provenance"]
                           : ["label","showLabel","appearancePalette","state","provenance"]
    if (typeof props !== "object" || sequence(props) || !Object.keys(props).every(key => allowed.includes(key))) return false
    const optional = (key,predicate) => !own(props,key) || props[key] === undefined || props[key] === null || predicate(props[key])
    return optional("appearancePalette", value=> typeof value==="string" && !!palette(value))
        && optional("title",value=>typeof value==="string")
        && optional("unit",value=>typeof value==="string")
        && optional("label",value=>typeof value==="string")
        && optional("showLabel",value=>typeof value==="boolean")
        && optional("value",value=>typeof value==="number" && Number.isFinite(value))
        && optional("status",value=>typeof value==="string")
        && optional("state",value=>typeof value==="string")
}
function directReadOnlyBindings(d, item) {
    const empty = value => value === undefined || value === null
        || (typeof value === "object" && (sequence(value) ? value.length === 0 : Object.keys(value).length === 0))
    if (!empty(item.actions) || !empty(item.actionModels) || !empty(item.memberPresentationRefs)) return false
    const models = item.bindingModels === undefined ? [] : item.bindingModels
    if (!sequence(models)) return false
    const allowed = d.type === "IndustrialMetricReadout" ? ["value", "status"] : ["state"]
    const seen = []
    const validKind = (value) => value === undefined || value === "" || value === "tag"
    const active = []
    for (const model of Array.from(models)) {
        if (!model || typeof model !== "object" || sequence(model)
                || (own(model,"enabled") && typeof model.enabled !== "boolean")) return false
        const target = model.targetProperty
        // Validate disabled declarations too; they never trigger a binding
        // or legacy fallback. A malformed/unsafe declaration is not qualified.
        if (typeof target !== "string" || !allowed.includes(target)
                || typeof model.sourceRef !== "string" || !model.sourceRef.trim()
                || model.sourcePath !== "value"
                || !validKind(model.kind) || !validKind(model.sourceKind) || !validKind(model.sourceType)
                || !(model.sourceType === "tag" || model.sourceKind === "tag" || model.kind === "tag")
                || own(model,"fallback") || own(model,"fallbackValue")
                || (own(model,"transformExpression") && model.transformExpression !== "")
                || (own(model,"transform") && model.transform !== "")
                || (own(model,"expression") && model.expression !== "")
                || !model.options || typeof model.options !== "object" || sequence(model.options)
                || Object.keys(model.options).some(key => key !== "valueType")
                || model.options.valueType !== (target === "value" ? "double" : "string")) return false
        if (model.enabled === false) continue
        if (seen.includes(target)) return false
        seen.push(target)
        active.push(model)
    }
    // BindingSpecBuilder falls back to the legacy map only when structured
    // models are absent. Allow exact compatibility mirrors only for ACTIVE
    // structured direct bindings, never a legacy-only source.
    if (!empty(item.bindings)) {
        if (typeof item.bindings !== "object") return false
        const rows = sequence(item.bindings) ? Array.from(item.bindings).map(m => ({target: m && m.targetProperty, mirror: m}))
            : Object.keys(item.bindings).map(target => ({target: target, mirror: item.bindings[target]}))
        const mirrorTargets = []
        for (const row of rows) {
            const target = row.target, mirror = row.mirror
            const m = active.find(model => model.targetProperty === target)
            if (!m || mirrorTargets.includes(target)) return false
            mirrorTargets.push(target)
            if (typeof mirror === "string") { if (mirror !== m.sourceRef) return false }
            else if (!mirror || typeof mirror !== "object" || sequence(mirror)
                     || (own(mirror,"tag") && mirror.tag !== m.sourceRef)
                     || (own(mirror,"sourceRef") && mirror.sourceRef !== m.sourceRef)
                     || (!own(mirror,"tag") && !own(mirror,"sourceRef"))
                     || (own(mirror,"sourcePath") && mirror.sourcePath !== "value")
                     || (own(mirror,"sourceType") && mirror.sourceType !== "tag")
                     || (own(mirror,"targetProperty") && mirror.targetProperty !== target)
                     || (own(mirror,"valueType") && mirror.valueType !== m.options.valueType)
                     || Object.keys(mirror).some(key => !["tag","sourceRef","sourcePath","sourceType","targetProperty","valueType"].includes(key))) return false
        }
    }
    return true
}
// Only the RuntimeScene's authoritative source projection selects origin.
// A mixed source set never upgrades to communication merely because one Tag is MQTT.
function originForSamples(samples, globalMock) {
    let simulated = globalMock === true, missing = false, unconfirmed = false
    for (const sample of samples) {
        const source = sample && typeof sample.source === "string" ? sample.source : ""
        const simulatedSource = source === "mock" || source === "simulation" || source === "simulated"
        if (simulatedSource) simulated = true
        const sequence = sample && sample.sequence
        const observed = sample && sample.observation === "observed"
            && (typeof sequence === "number" || (typeof sequence === "string" && /^[1-9][0-9]*$/.test(sequence)))
            && Number.isInteger(Number(sequence)) && Number(sequence) > 0
        if (!observed || source === "static") missing = true
        else if (!globalMock && !simulatedSource && source !== "mqtt") unconfirmed = true
    }
    if (!samples.length || missing || unconfirmed)
        return simulated ? "simulation-unverified" : unconfirmed ? "unknown" : "unobserved"
    return simulated ? "simulation" : "communication"
}
function originPresentation(origin, presentation) {
    const prefix = origin === "communication" ? "通信观测"
        : origin === "simulation" ? "仿真·非现场"
        : origin === "simulation-unverified" ? "仿真·非现场·来源未确认"
        : origin === "unknown" ? "来源未确认" : "无观测"
    return {state:presentation.state, tone:presentation.tone, text:prefix + " · " + presentation.text}
}
function originQualified(origin) { return origin === "communication" || origin === "simulation" }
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
