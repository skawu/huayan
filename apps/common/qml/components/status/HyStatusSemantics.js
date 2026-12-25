// One status-light presentation vocabulary. Input facts still belong to the
// project configuration or canonical tag source; this module only classifies.
.pragma library

function normalized(value) {
    if (value === undefined || value === null)
        return "unknown"
    if (typeof value !== "string" && typeof value !== "boolean" && typeof value !== "number")
        return "unknown"
    const token = String(value).trim().toLowerCase()
    switch (token) {
    case "normal": case "running": case "run": case "true": case "1":
    case "运行": case "正常":
        return "normal"
    case "stopped": case "stop": case "false": case "0":
    case "停止": case "停":
        return "stopped"
    case "alarm": case "danger": case "fault": case "故障": case "报警": case "告警":
        return "alarm"
    case "warn": case "warning": case "预警":
        return "warning"
    case "offline": case "disconnected": case "离线":
        return "offline"
    case "disabled": case "禁用":
        return "disabled"
    default:
        return "unknown"
    }
}

function configured(value) {
    const state = normalized(value)
    switch (state) {
    case "normal": return { state: state, tone: "good", text: "正常" }
    case "stopped": return { state: state, tone: "neutral", text: "停止" }
    case "alarm": return { state: state, tone: "critical", text: "告警" }
    case "warning": return { state: state, tone: "warning", text: "预警" }
    case "offline": return { state: state, tone: "neutral", text: "离线" }
    case "disabled": return { state: state, tone: "neutral", text: "禁用" }
    default: return { state: "unknown", tone: "neutral", text: "未知状态" }
    }
}

function sample(value, freshness, quality, connectivity, evaluationFailed) {
    if (evaluationFailed)
        return { state: quality === 1 ? "alarm" : "warning",
                 tone: quality === 1 ? "critical" : "warning",
                 text: quality === 1 ? "绑定失败·BAD" : "绑定求值失败" }
    if (connectivity === "disconnected" || connectivity === "error")
        return { state: "offline", tone: "neutral", text: "离线" }
    if (freshness === "stale")
        return { state: "warning", tone: "warning",
                 text: connectivity === "connected" ? "陈旧·待新样本" : "陈旧·历史" }
    if (freshness !== "fresh")
        return { state: "offline", tone: "neutral", text: "无观测数据" }
    if (connectivity !== "connected")
        return { state: "offline", tone: "neutral",
                 text: connectivity === "connecting" ? "连接中" : "连接未知" }
    if (quality === 1)
        return { state: "alarm", tone: "critical", text: "数据质量·BAD" }
    if (quality !== 0)
        return { state: "warning", tone: "warning", text: "数据质量不确定" }
    return configured(value)
}

// Equipment facts are independent of palette, page, and data source identity.
function finiteNumber(value) { return typeof value === "number" && Number.isFinite(value) }
function percent(value) { return finiteNumber(value) && value >= 0 && value <= 100 }
function device(kind, value, alarm, running, state) {
    const valid = kind === "pump" ? typeof running === "boolean" : percent(value)
    const make = (key, tone, text) => ({state: key, tone: tone, text: text})
    if (alarm === true || state === 2)
        return make("alarm", "critical", kind === "valve" && !valid ? "报警 · 开度未知" : "报警")
    if (state !== undefined && state !== null && state !== -1 && [0,1,2,3].indexOf(state) < 0)
        return make("unknown", "warning", "无效设备状态")
    if (state === 1) return make("offline", "neutral", "离线")
    if (state === 3) return make("warning", "warning", "预警")
    if (alarm !== undefined && alarm !== null && typeof alarm !== "boolean")
        return make("unknown", "warning", "无效告警状态")
    if (!valid) {
        if (kind !== "pump" && value !== undefined && value !== null)
            return make("unknown", "warning", kind === "valve" ? "无效开度" : "无效液位")
        return make("unknown", "neutral", kind === "pump" ? "运行状态未知" : kind === "valve" ? "开度未知" : "液位未知")
    }
    const text = kind === "pump" ? (running ? "运行" : "停止")
        : kind === "valve" ? (value > 0 ? "开启 " + value + "%" : "关闭 0%") : "液位 " + value + "%"
    if (alarm !== false && state !== 0) return make("unknown", "neutral", text + " · 告警未配置")
    return make(kind === "pump" && !running || kind === "valve" && value === 0 ? "stopped" : "normal",
        kind === "pump" && !running || kind === "valve" && value === 0 ? "neutral" : "good", text)
}
function deviceSample(kind, value, alarm, running, state, freshness, quality, connectivity, failed) {
    if (failed || freshness !== "fresh" || quality !== 0 || connectivity !== "connected")
        return sample(undefined, freshness, quality, connectivity, failed)
    return device(kind, value, alarm, running, state)
}
