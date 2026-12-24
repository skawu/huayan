.pragma library

// 本地导航历史，不是工程事实；实际打开仍由Controller事务核验。
function normalizedPath(path, windowsPaths) {
    const p = String(path || "")
    return windowsPaths ? p.replace(/\\/g, "/").toLowerCase() : p
}

function recordKey(id, path, windowsPaths) {
    return JSON.stringify([String(id || ""), normalizedPath(path, windowsPaths)])
}

function availability(path, exists) {
    if (!path) return null
    try {
        const value = exists(path)
        return typeof value === "boolean" ? value : null
    } catch (e) { return null }
}

function parseHistory(raw, defaultPath, exists, windowsPaths) {
    const result = Object.create(null)
    let data = null
    try { data = JSON.parse(String(raw || "{}")) } catch (e) { return result }
    if (!data || typeof data !== "object" || Array.isArray(data)) return result
    Object.keys(data).forEach(function (legacyKey) {
        const old = data[legacyKey]
        const rec = old && typeof old === "object" ? old : {}
        const id = String(rec.projectId || legacyKey)
        const t = Number(typeof old === "number" ? old : rec.t || 0)
        if (!id || !Number.isFinite(t) || t <= 0) return
        let path = String(rec.path || "")
        // Legacy projectId→time：仅接受Controller提供且实际可确认存在的位置。
        // 缺少事实或探测失败保留unknown，不捏造旧路径或冒充已知文件丢失。
        if (!path) {
            try {
                const candidate = String(defaultPath(id) || "")
                if (availability(candidate, exists) === true) path = candidate
            } catch (e) { }
        }
        const key = recordKey(id, path, windowsPaths)
        const previous = result[key]
        const favorite = rec.favorite === true || !!(previous && previous.favorite)
        if (!previous || t >= previous.t) {
            result[key] = { projectId: id, t: t, name: String(rec.name || ""), path: path, favorite: favorite }
        } else {
            previous.favorite = favorite
        }
    })
    return result
}

function recordAccess(history, id, name, path, now, windowsPaths) {
    id = String(id || "")
    path = String(path || "")
    const t = Number(now)
    if (!id || !path || !Number.isFinite(t) || t <= 0) return false
    const key = recordKey(id, path, windowsPaths)
    const unknownKey = recordKey(id, "", windowsPaths)
    const old = history[key] || history[unknownKey] || {}
    history[key] = { projectId: id, t: t, name: String(name || old.name || ""), path: path,
                     favorite: old.favorite === true || !!(history[unknownKey] && history[unknownKey].favorite) }
    // 新的真实访问替代同一ID无法定位的legacy记录；其他已知路径副本不覆盖。
    delete history[unknownKey]
    return true
}

function favorite(history, key, selected) {
    const rec = history[String(key || "")]
    if (!rec || !(rec.t > 0)) return false
    rec.favorite = selected === true
    return true
}

function removeMissing(history, key, exists, activeKey) {
    key = String(key || "")
    const rec = history[key]
    if (!rec || key === activeKey || !rec.path || availability(rec.path, exists) !== false) return false
    // 只删UI历史；不调用任何工程删除API。未知位置及探测失败都不当作已知missing。
    delete history[key]
    return true
}

// These functions use only value snapshots; never probe the filesystem during list projection.
function cachedAvailability(cache, path, windowsPaths) {
    const key = normalizedPath(path, windowsPaths)
    return key && Object.prototype.hasOwnProperty.call(cache || {}, key) ? cache[key] : undefined
}

function probePaths(history, defaultPath, windowsPaths) {
    const seen = Object.create(null)
    const result = []
    Object.keys(history).sort(function(a,b) { return history[b].t - history[a].t }).forEach(function(key) {
        const rec = history[key]
        let path = rec.path
        if (!path) {
            try { path = String(defaultPath(rec.projectId) || "") } catch(e) { path = "" }
        }
        const normalized = normalizedPath(path, windowsPaths)
        if (!normalized || seen[normalized]) return
        seen[normalized] = true
        result.push(path)
    })
    return result
}

function prioritizePaths(queue, displayed, windowsPaths) {
    const wanted = Object.create(null)
    ;(displayed || []).forEach(function(row) { wanted[normalizedPath(row.path, windowsPaths)] = true })
    return queue.filter(function(path) { return wanted[normalizedPath(path, windowsPaths)] })
        .concat(queue.filter(function(path) { return !wanted[normalizedPath(path, windowsPaths)] }))
}

function mergeProbeResults(cache, generation, reply, windowsPaths) {
    if (!reply || Number(reply.generation) !== Number(generation)) return false
    ;(reply.results || []).forEach(function(result) {
        const key = normalizedPath(result.path, windowsPaths)
        if (key) cache[key] = result.known === true ? result.available === true : null
    })
    return true
}

function rows(list, history, cache, defaultPath, windowsPaths) {
    const metadata = Object.create(null)
    ;(list || []).forEach(function (p) {
        const id = String((p || {}).projectId || "")
        if (!id || typeof defaultPath !== "function") return
        try {
            const path = String(defaultPath(id) || "")
            if (path)
                metadata[recordKey(id, path, windowsPaths)] = p
        } catch (e) { }
    })
    const result = Object.keys(history).map(function (key) {
        const rec = history[key]
        const meta = metadata[key] || {}
        const state = cachedAvailability(cache, rec.path, windowsPaths)
        return { recordKey: key, projectId: rec.projectId, name: String(rec.name || meta.name || "工程"),
                 description: String(meta.description || ""), industry: String(meta.industry || ""),
                 scenario: String(meta.scenario || ""), status: String(meta.status || ""),
                 path: rec.path, lastAccess: rec.t, favorite: rec.favorite,
                 available: state === true, availabilityKnown: state === true || state === false,
                 availabilityPending: !!rec.path && state === undefined }
    })
    return result.sort(function (a, b) {
        return (b.lastAccess - a.lastAccess) || (a.recordKey < b.recordKey ? -1 : a.recordKey > b.recordKey ? 1 : 0)
    })
}

function filteredRows(items, rawQuery, filterMode, windowsPaths) {
    const query = String(rawQuery || "").trim().toLowerCase()
    const pathQuery = normalizedPath(query, windowsPaths).toLowerCase()
    const filtered = (items || []).filter(function (row) {
        if (filterMode === 1 && !row.favorite) return false
        if (filterMode === 2 && row.available) return false
        if (filterMode === 0 && !query && !row.available && !row.availabilityPending) return false
        return !query || String(row.name || "").toLowerCase().indexOf(query) >= 0
            || normalizedPath(row.path, windowsPaths).toLowerCase().indexOf(pathQuery) >= 0
    })
    return filterMode === 0 && !query ? filtered.slice(0, 8) : filtered
}
