.pragma library

// Pure read-only derivation. Never infer object identity from an asset, title,
// member owner or a Tag; never commit, migrate or repair a document.
function present(value) { return value !== undefined && value !== null }
function text(value) { return typeof value === "string" && value.trim().length > 0 }
function list(value) {
    // QVariantList is a Qt sequence proxy rather than a JS Array in QV4.
    // Require actual callable sequence methods; a JSON map carrying "length"
    // (or strings called map/slice) cannot pass this structural check.
    return value && (Array.isArray(value) || (typeof value.map === "function" && typeof value.slice === "function"))
        && Number.isSafeInteger(value.length) && value.length >= 0
        ? Array.from(value) : null
}
function unique(rows, key, value) {
    if (!text(value)) return null
    const matches = (rows || []).filter(row => row && row[key] === value)
    return matches.length === 1 ? matches[0] : null
}
function typeKind(type) {
    switch (String(type || "").toLowerCase()) {
    case "bool": case "boolean": return "bool"
    case "int": case "int64": case "integer": return "int"
    case "double": case "number": return "number"
    default: return String(type || "")
    }
}
function resolveOwner(objects, types, id) {
    const object = unique(objects, "id", id)
    if (!object || !object.typeRef || !text(object.typeRef.id) || !text(object.typeRef.version)) return null
    const matches = (types || []).filter(t => t && t.id === object.typeRef.id && t.version === object.typeRef.version)
    if (matches.length !== 1) return null
    return { object: object, type: matches[0], label: text(object.name) ? object.name : object.id }
}
function assetIdentity(item, installed, project) {
    const id = item.assetId, version = item.sourceVersion, source = item.assetSource
    const result = {state:"unspecified", label:"未明确资产 ID", definition:null}
    if (!present(id) || id === "") return result
    if (!text(id)) return {state:"invalid",label:"资产 ID 声明无效",definition:null}
    if (present(version) && version !== "" && !text(version))
        return {state:"invalid",label:id + " · 版本声明无效",definition:null}
    if (present(source) && source !== "" && source !== "installed" && source !== "project")
        return {state:"invalid",label:id + " · 来源声明无效",definition:null}
    const entries = source === "project" ? project : source === "installed" ? installed : installed.concat(project)
    const byId = entries.filter(entry => entry && entry.id === id)
    const suffix = text(version) ? " @ " + version : " · 版本未锁定"
    if (!byId.length) return {state:"unresolved",label:id + suffix + " · 目录未解析",definition:null}
    const candidates = byId.filter(entry => (!text(version) || entry.version === version) && entry.type === item.type)
    if (candidates.length !== 1)
        return {state:"unresolved",label:id + suffix + " · 版本/类型未唯一解析",definition:null}
    const def = candidates[0]
    if ((present(item.designerEntryUri) && item.designerEntryUri !== "" && (!text(item.designerEntryUri) || item.designerEntryUri !== def.designerEntryUri))
        || (present(item.runtimeEntryUri) && item.runtimeEntryUri !== "" && (!text(item.runtimeEntryUri) || item.runtimeEntryUri !== def.runtimeEntryUri)))
        return {state:"unresolved",label:id + suffix + " · 渲染入口不一致",definition:null}
    return {state:text(version) ? "matched" : "unpinned",label:id + suffix,definition:def}
}
function explicitObject(item, objects, types) {
    if (!present(item.objectRef) || item.objectRef === "")
        return {state:"unspecified",label:"未显式指定对象投影"}
    if (!text(item.objectRef))
        return {state:"invalid",label:"显式对象引用格式未明确"}
    const owner = resolveOwner(objects,types,item.objectRef)
    return owner ? {state:"matched",label:owner.label + " · 显式对象投影"}
                 : {state:"invalid",label:"显式对象引用未唯一解析：" + item.objectRef}
}
function memberIdentity(item, pageId, objects, types, connections, allRefs, schema) {
    const result = {state:"none", label:"无成员表现引用", count:0, owners:[],
                    unresolved:0, invalid:0, conflicts:[]}
    if (item.memberPresentationRefs === undefined) return result
    const refs = list(item.memberPresentationRefs)
    if (!refs) { result.state="invalid"; result.label="成员表现引用结构无效"; return result }
    if (!refs.length) return result
    result.count=refs.length
    // Cross-representation declarations are reported even when a member
    // reference itself is malformed. No source is selected on the user's behalf.
    let targets = []
    const models = list(item.bindingModels)
    if (models) targets = models.filter(m => m && (m.sourceType === "tag" || m.sourceKind === "tag" || m.kind === "tag" || !m.sourceType)).map(m => m.targetProperty)
    const simple = list(item.bindings)
    if (simple) targets = targets.concat(simple.filter(b => b).map(b => b.targetProperty))
    else if (item.bindings && typeof item.bindings === "object")
        targets = targets.concat(Object.keys(item.bindings))
    const seen = []
    const owners = []
    for (const ref of refs) {
        if (!ref || !text(ref.targetProperty)) { result.invalid++; continue }
        if (targets.includes(ref.targetProperty) && !result.conflicts.includes(ref.targetProperty))
            result.conflicts.push(ref.targetProperty)
        // The page/widget-qualified Controller projection and raw reference
        // must correspond exactly; duplicate global IDs and target properties
        // do not establish a unique relationship.
        const same = unique(allRefs,"id",ref.id)
        const owner = resolveOwner(objects,types,ref.objectInstanceId)
        const connection = unique(connections,"id",ref.connectionId)
        const member = owner ? unique(list(owner.type.members),"id",ref.memberId) : null
        const property = (schema || []).filter(p => p && p.id === ref.targetProperty && p.kind === "bindable")
        const target = connection ? connection.target : null
        if (!same || same.pageId !== pageId || same.widgetId !== item.id
            || same.targetProperty !== ref.targetProperty || same.connectionId !== ref.connectionId
            || same.objectInstanceId !== ref.objectInstanceId || same.memberId !== ref.memberId
            || same.status !== ref.status || refs.filter(r => r && r.targetProperty === ref.targetProperty).length !== 1
            || seen.includes(ref.targetProperty) || ref.status !== "draft" || !owner || !member
            || member.category !== "measurement" || property.length !== 1
            || (typeKind(property[0].valueType) !== "tag" && typeKind(property[0].valueType) !== typeKind(member.valueType))
            || !target || target.objectInstanceId !== ref.objectInstanceId || target.memberId !== ref.memberId
            || target.typeVersion !== owner.object.typeRef.version
            || connection.direction !== "Read" || connection.formation !== "Direct"
            || connection.resolution !== "Unresolved") {
            result.invalid++; continue
        }
        seen.push(ref.targetProperty)
        if (!owners.some(entry => entry.id === owner.object.id))
            owners.push({id:owner.object.id,name:owner.label})
        result.unresolved++
    }
    result.owners=owners
    if (result.invalid) {
        result.state="invalid"
        result.label=(owners.length ? owners.map(o=>o.name).join("、") + "；" : "") + String(result.invalid) + " 项成员关联不可确认"
        if (result.unresolved) result.label += "；另 " + result.unresolved + " 项设计引用未解析"
    } else {
        result.state=owners.length === 1 ? "single-owner" : "multiple-owners"
        result.label=owners.map(o=>o.name).join("、") + " · " + result.unresolved + " 项设计引用未解析"
    }
    return result
}
