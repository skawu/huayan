.pragma library

// 设计器目录常量（模板 / 组件库 / 资产），从 HyDesignerWindow.qml 主壳抽离，
// 降低主壳体量。配合 T6-1（拆分 HyDesignerWindow.qml）。

function templateCatalog() {
    return [
        { key: "overview-p0", label: "Overview P0 Template", shortLabel: "Overview P0", description: "P0 central control overview starter for the second reference page.", background: "#08131f" },
        { key: "overview", label: "Overview Template", shortLabel: "Overview", description: "KPI and summary-first control room page.", background: "#08131f" },
        { key: "process-p0", label: "Process P0 Template", shortLabel: "Process P0", description: "P0 conveyor and transfer replication starter for the first reference page.", background: "#08141f" },
        { key: "video-p0", label: "Video P0 Template", shortLabel: "Video P0", description: "P0 joint video and monitoring starter for the third reference page.", background: "#08111b" },
        { key: "process", label: "Process Template", shortLabel: "Process", description: "Flow, equipment, and chain monitoring page.", background: "#091723" },
        { key: "detail", label: "Detail Template", shortLabel: "Detail", description: "Subsystem detail and data aggregation page.", background: "#0a1521" },
        { key: "video", label: "Video Template", shortLabel: "Video", description: "Video wall with alarms and status sidebars.", background: "#08111b" }
    ]
}

function libraryCatalog() {
    return [
        { category: "Video Header", kind: "IndustrialPageHeader", label: "Video Command Header", fill: "#5d9fff", detail: "Top command header for the third P0 video page", sourceType: "designer" },
        { category: "Video Wall", kind: "HyIndustrialVideoTile", label: "Video Wall Tile", fill: "#5d9fff", detail: "Primary camera tile for the third P0 video page", sourceType: "designer" },
        { category: "Monitor Summary", kind: "HyIndustrialSideStatusPanel", label: "Monitor Summary Panel", fill: "#42d0c4", detail: "State and watch summary block for the third P0 video page", sourceType: "designer" },
        { category: "Alarm / Event", kind: "HyIndustrialEventList", label: "Event Queue", fill: "#ffb347", detail: "Joint event queue block for the third P0 video page", sourceType: "designer" },
        { category: "Alarm / Event", kind: "IndustrialAlarmTable", label: "Alarm Verification Table", fill: "#ffb347", detail: "Alarm verification block for the third P0 video page", sourceType: "designer" },
        { category: "Joint Monitor Strip", kind: "IndustrialSummaryStrip", label: "Joint Monitor Strip", fill: "#24c996", detail: "Bottom joint monitoring strip for the third P0 video page", sourceType: "designer" },
        { category: "P0 Video Presets", kind: "P0VideoPresetHeader", label: "Video Header Preset", fill: "#5d9fff", detail: "Command header preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetWall", label: "Video Wall Preset", fill: "#5d9fff", detail: "Six-feed video wall preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetRail", label: "Operations Rail Preset", fill: "#46d0c7", detail: "Operations rail preset for the third P0 video page", sourceType: "preset" },
        { category: "P0 Video Presets", kind: "P0VideoPresetBand", label: "Joint Monitor Band Preset", fill: "#27c89f", detail: "Bottom joint monitor band preset for the third P0 video page", sourceType: "preset" },
        { category: "Overview Header", kind: "HyIndustrialOverviewHeaderSection", label: "Overview Header Section", fill: "#35b8ff", detail: "Top command header construct for the second P0 overview page", sourceType: "designer" },
        { category: "KPI / Summary", kind: "HyIndustrialOverviewKpiBand", label: "Overview KPI Band", fill: "#2ec5ff", detail: "Top KPI band construct for the second P0 overview page", sourceType: "designer" },
        { category: "Monitoring Blocks", kind: "HyIndustrialOverviewMainRegion", label: "Overview Main Region", fill: "#2f93ff", detail: "Central monitoring posture block for the second P0 overview page", sourceType: "designer" },
        { category: "Monitoring Blocks", kind: "IndustrialStatusCard", label: "Overview Status Card", fill: "#2fd6a7", detail: "Status summary card for the second P0 overview page", sourceType: "designer" },
        { category: "Status / Alarm Rails", kind: "HyIndustrialOverviewSummaryRail", label: "Overview Summary Rail", fill: "#ffb347", detail: "Right-side alarm and status rail for the second P0 overview page", sourceType: "designer" },
        { category: "Summary Strip", kind: "HyIndustrialOverviewBottomSummary", label: "Overview Bottom Summary", fill: "#24c996", detail: "Bottom overview summary strip for the second P0 page", sourceType: "designer" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetHeader", label: "Command Header Preset", fill: "#35b8ff", detail: "Command header preset for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetKpiBand", label: "KPI Band Preset", fill: "#2ec5ff", detail: "Top KPI band for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetAreaMatrix", label: "Area Matrix Preset", fill: "#2f93ff", detail: "Central overview area matrix for the second P0 overview page", sourceType: "preset" },
        { category: "P0 Overview Presets", kind: "P0OverviewPresetAlertRail", label: "Alert Rail Preset", fill: "#ffb347", detail: "Right-side alarm and dispatch rail for the second P0 overview page", sourceType: "preset" },
        { category: "Layout", kind: "IndustrialPageHeader", label: "IndustrialPageHeader", fill: "#35b8ff", detail: "Top banner for industrial templates", sourceType: "designer" },
        { category: "Layout", kind: "HyIndustrialRegionPanel", label: "HyIndustrialRegionPanel", fill: "#2f93ff", detail: "Section frame for process or overview areas", sourceType: "designer" },
        { category: "Layout", kind: "IndustrialSummaryStrip", label: "IndustrialSummaryStrip", fill: "#24c996", detail: "Bottom strip for operator notes and KPIs", sourceType: "designer" },
        { category: "Layout", kind: "TextLabel", label: "Text Label", fill: "#70b8ff", detail: "Annotation and labels", sourceType: "widget" },
        { category: "Monitoring", kind: "IndustrialMetricCard", label: "IndustrialMetricCard", fill: "#2ec5ff", detail: "KPI block with value and label", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialStatusCard", label: "IndustrialStatusCard", fill: "#2fd6a7", detail: "State summary or equipment health card", sourceType: "designer" },
        { category: "Monitoring", kind: "IndustrialAlarmTable", label: "IndustrialAlarmTable", fill: "#ffb347", detail: "Alarm and event list region", sourceType: "designer" },
        { category: "Monitoring", kind: "HyIndustrialTrendPanel", label: "HyIndustrialTrendPanel", fill: "#58ccff", detail: "Trend and summary panel", sourceType: "designer" },
        { category: "Monitoring", kind: "HyIndustrialSideStatusPanel", label: "HyIndustrialSideStatusPanel", fill: "#42d0c4", detail: "Right-side condensed status stack", sourceType: "designer" },
        { category: "Monitoring", kind: "HyIndustrialVideoTile", label: "HyIndustrialVideoTile", fill: "#5d9fff", detail: "Industrial monitoring tile for camera feeds", sourceType: "designer" },
        { category: "Monitoring", kind: "TrendChart", label: "Trend Chart", fill: "#45d483", detail: "Historical trend chart", sourceType: "widget" },
        { category: "Monitoring", kind: "BarChart", label: "Bar Chart", fill: "#6cc0ff", detail: "Category chart", sourceType: "widget" },
        { category: "Monitoring", kind: "Indicator", label: "Indicator", fill: "#52c7ff", detail: "Runtime-facing status indicator", sourceType: "widget" },
        { category: "Main Conveyor", kind: "HyIndustrialConveyorSegment", label: "HyIndustrialConveyorSegment", fill: "#4ed4bf", detail: "Primary belt segment for the P0 mainline replica page", sourceType: "designer" },
        { category: "Drive End / Tail End", kind: "HyIndustrialConveyorSegment", label: "Conveyor Head Tail", fill: "#36c7b0", detail: "Head-end or tail-end conveyor variant for the P0 replica page", sourceType: "designer" },
        { category: "Storage Bin", kind: "HyIndustrialSiloUnit", label: "HyIndustrialSiloUnit", fill: "#5dc6ff", detail: "Storage bin and silo routing block", sourceType: "designer" },
        { category: "Crusher Unit", kind: "HyIndustrialEquipmentBlock", label: "Crusher Unit", fill: "#ff9966", detail: "Primary crushing node for the P0 process page", sourceType: "designer" },
        { category: "Feeder Unit", kind: "HyIndustrialEquipmentBlock", label: "Feeder Unit", fill: "#63bfff", detail: "Feeding and discharge unit for transfer into storage routing", sourceType: "designer" },
        { category: "Transfer Chute", kind: "HyIndustrialFlowConnector", label: "Transfer Chute", fill: "#49b6ff", detail: "Main transfer route and chute segment", sourceType: "designer" },
        { category: "Route Marker", kind: "IndustrialStatusLight", label: "Route Marker", fill: "#4ee4a2", detail: "Route state point, interlock, or route lamp", sourceType: "designer" },
        { category: "Local Annotation", kind: "TextLabel", label: "Local Annotation", fill: "#70b8ff", detail: "Inline process note, route note, or equipment callout", sourceType: "widget" },
        { category: "P0 Presets", kind: "P0PresetMainline", label: "Mainline Conveyor Preset", fill: "#3dd3b8", detail: "Mainline belt segment with route marker for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetCrusher", label: "Crusher Station Preset", fill: "#ff9966", detail: "Crusher unit with upstream/downstream note for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetFeederTransfer", label: "Feeder Transfer Preset", fill: "#5cbcff", detail: "Feeder-to-chute transfer block for the P0 process page", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetDualSilo", label: "Dual Silo Routing Preset", fill: "#5dc6ff", detail: "Dual storage routing structure with route markers", sourceType: "preset" },
        { category: "P0 Presets", kind: "P0PresetRouteAnnotation", label: "Route Annotation Preset", fill: "#70b8ff", detail: "Local route note and operator annotation strip for the P0 process page", sourceType: "preset" },
        { category: "Process", kind: "Pump", label: "Pump", fill: "#34d399", detail: "Process pump symbol", sourceType: "widget" },
        { category: "Process", kind: "Valve", label: "Valve", fill: "#ff6b6b", detail: "Valve symbol", sourceType: "widget" },
        { category: "Process", kind: "Tank", label: "Tank", fill: "#79b8ff", detail: "Tank level symbol", sourceType: "widget" },
        { category: "Process", kind: "Motor", label: "Motor", fill: "#fbbf24", detail: "Motor status symbol", sourceType: "widget" },
        { category: "Process", kind: "Gauge", label: "Gauge", fill: "#f97316", detail: "Analog gauge", sourceType: "widget" }
    ]
}

function assetCatalog() {
    return [
        { category: "Overview Signals", name: "Gauge", file: "gauge.svg", fill: "#f9a64a", detail: "KPI and overview instrumentation signal" },
        { category: "Overview Signals", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Compact exception or dispatch indicator" },
        { category: "Overview Signals", name: "Panel Divider", file: "panel-divider.svg", fill: "#58a5ff", detail: "Overview framing and separation icon" },
        { category: "Overview Alerts", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm and caution signal for overview lanes" },
        { category: "Overview Alerts", name: "CCTV Camera", file: "camera-cctv-realistic.svg", fill: "#4bb7ff", detail: "Field monitoring source for overview side rails" },
        { category: "Conveying Mainline", name: "Belt Conveyor", file: "belt-conveyor-realistic.svg", fill: "#4fe0c1", detail: "Primary mainline conveyor used in the P0 process replica page" },
        { category: "Conveying Mainline", name: "Drive Motor", file: "motor-realistic.svg", fill: "#ffc857", detail: "Drive-end motor asset for mainline conveyor head or tail" },
        { category: "Conveying Mainline", name: "Feeder", file: "feeder-realistic.svg", fill: "#59c9ff", detail: "Feed splitter and discharge feeder asset" },
        { category: "Transfer / Chute", name: "Chute", file: "chute-realistic.svg", fill: "#53c2ff", detail: "Drop chute and route-transfer branch asset" },
        { category: "Transfer / Chute", name: "Flow Arrow", file: "flow-arrow.svg", fill: "#58c2ff", detail: "Directional route arrow used in transfer logic" },
        { category: "Storage", name: "Silo", file: "silo-realistic.svg", fill: "#69c7ff", detail: "Storage bin and silo body asset" },
        { category: "Crushing / Feeding", name: "Crusher", file: "crusher-realistic.svg", fill: "#ff936c", detail: "Crusher and heavy process unit asset" },
        { category: "Crushing / Feeding", name: "Feeder Drive", file: "feeder-realistic.svg", fill: "#5cbcff", detail: "Feeding unit used before transfer into storage routing" },
        { category: "Pumps & Valves", name: "Pump", file: "pump-realistic.svg", fill: "#43d2b4", detail: "Centrifugal pump and transfer unit asset" },
        { category: "Pumps & Valves", name: "Valve", file: "valve-realistic.svg", fill: "#ff7979", detail: "Manual or motorized valve asset" },
        { category: "Pumps & Valves", name: "Motor", file: "motor-realistic.svg", fill: "#ffc857", detail: "Drive motor and power unit asset" },
        { category: "Ventilation", name: "Fan", file: "fan-realistic.svg", fill: "#7fd5ff", detail: "Ventilation and airflow asset" },
        { category: "Video & Monitoring", name: "CCTV Camera", file: "camera-cctv-realistic.svg", fill: "#4bb7ff", detail: "Industrial surveillance camera asset" },
        { category: "Video & Monitoring", name: "Gauge", file: "gauge.svg", fill: "#f9a64a", detail: "Meter or KPI instrumentation icon" },
        { category: "Video & Monitoring", name: "Video Frame", file: "video-frame.svg", fill: "#58a5ff", detail: "Video tile frame overlay" },
        { category: "Video Operations", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Joint command event or dispatch indicator" },
        { category: "Video Operations", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm verification cue for the third P0 video page" },
        { category: "Route Status", name: "Warning", file: "warning-triangle.svg", fill: "#ffb54a", detail: "Alarm and attention symbol for route issues" },
        { category: "Route Status", name: "Alert Badge", file: "alert-badge.svg", fill: "#ff8c6b", detail: "Compact route exception or interlock badge" }
    ]
}

// Shared source/version decision for canvas and project impact view. Never pick a
// first/last version from an ambiguous catalog or infer a version for legacy items.
function resolveComponentVersion(widget, installed, project) {
    const w = widget || {}
    const id = String(w.assetId || w.componentType || "")
    const version = String(w.sourceVersion || "")
    const declared = String(w.assetSource || "")
    const result = (state, source, definition) => ({state: state, source: source, definition: definition || null})
    if (!id || (!w.assetId && !version && !declared)) return result("untracked", "")
    if (!version) return result("unlocked", declared)
    if (declared && declared !== "installed" && declared !== "project") return result("blocked", declared)
    const match = entries => Array.from(entries || []).filter(c => c && String(c.id || "") === id)
    const a = declared === "project" ? [] : match(installed)
    const u = declared === "installed" ? [] : match(project)
    if (a.length && u.length) return result("blocked", "")
    const source = declared || (u.length ? "project" : (a.length ? "installed" : ""))
    const candidates = u.length ? u : a
    if (candidates.length !== 1 || !candidates[0].version) return result("blocked", source)
    const def = candidates[0]
    return result(String(def.version) === version ? "current" : "upgrade", source, def)
}

// Only an exact installed identity supplies locked-instance property metadata.
function instanceMetadataDecision(widget, installed, project) {
    const w = widget || {}
    const id = String(w.assetId || "")
    const version = String(w.sourceVersion || "")
    const source = String(w.assetSource || "")
    const result = (state, properties) => ({state: state, properties: properties || []})
    if (source === "project") return result("legacy")
    if (!id || !version) return source === "installed" ? result("blocked") : result("legacy")
    if (!w.fromAssetCatalog && !source) return result("legacy")
    if (source && source !== "installed") return result("blocked")
    const matches = entries => Array.from(entries || []).filter(c => c && String(c.id || "") === id && String(c.version || "") === version)
    const a = matches(installed)
    if (!source) {
        const u = matches(project)
        if (u.length) return a.length || u.length !== 1 ? result("blocked") : result("legacy")
    }
    if (a.length !== 1 || String(a[0].type || "") !== String(w.type || "")
            || a[0].propertySchema === undefined || a[0].propertySchema === null)
        return result("blocked")
    return result("verified", Array.from(a[0].propertySchema))
}

// Read-only editing projection. Editable and bindable declarations describe
// capabilities of one engineering property, never two independent values.
function uniquePropertyRows(schema) {
    const rows = []
    const byId = new Map()
    const typeKind = function(t) {
        t = String(t || "").toLowerCase()
        if (t === "boolean") return "bool"
        if (t === "int" || t === "integer") return "int64"
        if (t === "float" || t === "number" || t === "real") return "double"
        return t
    }
    for (const raw of Array.from(schema || [])) {
        const id = String((raw || {}).id || "")
        if (!id) continue
        const kind = String(raw.kind || "")
        let row = byId.get(id)
        if (!row) {
            row = Object.assign({}, raw, {id: id, editable: false, bindable: false, conflict: false})
            byId.set(id, row)
            rows.push(row)
        } else {
            if (row.valueType && raw.valueType && typeKind(row.valueType) !== typeKind(raw.valueType))
                row.conflict = true
            if (row.unit && raw.unit && row.unit !== raw.unit) row.conflict = true
            if (row.defaultValue !== undefined && raw.defaultValue !== undefined
                    && JSON.stringify(row.defaultValue) !== JSON.stringify(raw.defaultValue))
                row.conflict = true
            for (const key of ["name", "unit", "valueType", "defaultValue"])
                if ((row[key] === undefined || row[key] === null || row[key] === "") && raw[key] !== undefined)
                    row[key] = raw[key]
        }
        row.editable = row.editable || kind === "editable"
        row.bindable = row.bindable || kind === "bindable"
    }
    return rows
}
function propertyReadingName(desc) {
    const d = desc || {}
    const raw = String(d.name || d.id || "")
    // Existing asset metadata names "live value" describe the Runtime
    // target, not a Designer input. The field is always a design value here.
    if (raw === "实时值") return "数值"
    const labels = { value: "数值", state: "状态", status: "状态", label: "标签文本",
        showLabel: "显示标签", title: "标题", unit: "单位", trend: "趋势",
        emphasis: "强调显示", dischargePressure: "出口压力", flowRate: "流量",
        rpm: "转速", valveOpening: "开度", level: "液位", temperature: "温度" }
    if (raw === d.id && Object.prototype.hasOwnProperty.call(labels, raw)) return labels[raw]
    return raw || "属性"
}
