.pragma library

// 设计器 P0 预设元件插入布局逻辑，从 HyDesignerWindow.qml 主壳抽离（T6-1 第五刀）。
// 模块保持无状态：预设参数字典读取、元件插入、状态条文案均通过 ctx 回调注入，
// 主壳以委托包装调用，保证零调用点改动。
//
// ctx 约定：
//   presetConfigFor(presetKind)            -> 预设参数字典
//   addPresetComponent(group, kind, title, color, options) -> void
//   setStatus(message)                     -> void

function insertP0Preset(presetKind, ctx) {
    var presetConfig = ctx.presetConfigFor(presetKind)
    if (presetKind === "P0PresetMainline") {
        ctx.addPresetComponent("P0 Mainline Conveyor", "HyIndustrialConveyorSegment", presetConfig.label, "#3dd3b8", {
            x: 248,
            y: 332,
            width: presetConfig.length,
            height: 78,
            properties: {
                libraryCategory: "P0 Presets",
                assetHint: "belt-conveyor-realistic.svg",
                routeTag: presetConfig.routeTag
            }
        })
        ctx.addPresetComponent("P0 Mainline Conveyor", "IndustrialStatusLight", presetConfig.routeTag, "#4ee4a2", { x: 248 + presetConfig.length + 16, y: 320, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
        ctx.addPresetComponent("P0 Mainline Conveyor", "TextLabel", presetConfig.label + " Tag", "#70b8ff", { x: 260, y: 302, width: 188, height: 30, properties: { text: presetConfig.label + " / " + presetConfig.routeTag } })
        ctx.addPresetComponent("P0 Mainline Conveyor", "TextLabel", "Mainline Note", "#70b8ff", { x: 286, y: 420, width: 220, height: 28, properties: { text: "Main conveying backbone / drive side" } })
        ctx.setStatus("Inserted P0 preset Mainline Conveyor")
        return true
    }
    if (presetKind === "P0PresetCrusher") {
        ctx.addPresetComponent("P0 Crusher Station", "HyIndustrialEquipmentBlock", presetConfig.title, "#ff9966", { x: 520, y: 300, width: 186, height: 128, properties: { libraryCategory: "P0 Presets", assetHint: "crusher-realistic.svg" } })
        ctx.addPresetComponent("P0 Crusher Station", "TextLabel", presetConfig.title + " Note", "#70b8ff", { x: 534, y: 272, width: 168, height: 40, properties: { text: presetConfig.note } })
        ctx.addPresetComponent("P0 Crusher Station", "IndustrialStatusLight", "Crusher State", "#f7b34a", { x: 708, y: 316, width: 72, height: 72, properties: { libraryCategory: "P0 Presets" } })
        ctx.addPresetComponent("P0 Crusher Station", "TextLabel", "Crusher Link", "#70b8ff", { x: 542, y: 434, width: 190, height: 28, properties: { text: "Primary reduction / route continuity" } })
        ctx.setStatus("Inserted P0 preset Crusher Station")
        return true
    }
    if (presetKind === "P0PresetFeederTransfer") {
        ctx.addPresetComponent("P0 Feeder Transfer", "HyIndustrialEquipmentBlock", presetConfig.title, "#63bfff", { x: 900, y: 300, width: 166, height: 124, properties: { libraryCategory: "P0 Presets", assetHint: "feeder-realistic.svg" } })
        ctx.addPresetComponent("P0 Feeder Transfer", "HyIndustrialFlowConnector", presetConfig.note, "#49b6ff", { x: 1074, y: 308, width: 138, height: 92, properties: { libraryCategory: "P0 Presets" } })
        ctx.addPresetComponent("P0 Feeder Transfer", "TextLabel", "CH-01", "#70b8ff", { x: 1040, y: 274, width: 140, height: 30, properties: { text: presetConfig.note } })
        ctx.addPresetComponent("P0 Feeder Transfer", "IndustrialStatusLight", "Split State", "#f7b34a", { x: 1118, y: 226, width: 64, height: 64, properties: { libraryCategory: "P0 Presets" } })
        ctx.setStatus("Inserted P0 preset Feeder Transfer")
        return true
    }
    if (presetKind === "P0PresetDualSilo") {
        ctx.addPresetComponent("P0 Dual Silo Routing", "HyIndustrialSiloUnit", presetConfig.leftLabel, "#5dc6ff", { x: 1218, y: 224, width: 176, height: 212, properties: { libraryCategory: "P0 Presets", assetHint: "silo-realistic.svg" } })
        ctx.addPresetComponent("P0 Dual Silo Routing", "HyIndustrialSiloUnit", presetConfig.rightLabel, "#5dc6ff", { x: 1218, y: 456, width: 176, height: 212, properties: { libraryCategory: "P0 Presets", assetHint: "silo-realistic.svg" } })
        ctx.addPresetComponent("P0 Dual Silo Routing", "IndustrialStatusLight", presetConfig.routeAText, "#4ee4a2", { x: 1160, y: 250, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
        ctx.addPresetComponent("P0 Dual Silo Routing", "IndustrialStatusLight", presetConfig.routeBText, "#f7b34a", { x: 1160, y: 474, width: 82, height: 82, properties: { libraryCategory: "P0 Presets" } })
        ctx.addPresetComponent("P0 Dual Silo Routing", "TextLabel", "Storage Routing Note", "#70b8ff", { x: 1188, y: 188, width: 188, height: 36, properties: { text: presetConfig.routeAText + " / " + presetConfig.routeBText } })
        ctx.addPresetComponent("P0 Dual Silo Routing", "TextLabel", "Reclaim Header", "#70b8ff", { x: 1210, y: 676, width: 208, height: 30, properties: { text: "Storage / reclaim discharge unit" } })
        ctx.setStatus("Inserted P0 preset Dual Silo Routing")
        return true
    }
    if (presetKind === "P0PresetRouteAnnotation") {
        ctx.addPresetComponent("P0 Route Annotation", "TextLabel", presetConfig.title, "#70b8ff", { x: 932, y: 286, width: 292, height: 48, properties: { text: presetConfig.note } })
        ctx.addPresetComponent("P0 Route Annotation", "TextLabel", "Local Route Note", "#70b8ff", { x: 1012, y: 104, width: 164, height: 34, properties: { text: presetConfig.title } })
        ctx.addPresetComponent("P0 Route Annotation", "TextLabel", "Dispatch Strip", "#70b8ff", { x: 930, y: 344, width: 298, height: 34, properties: { text: "Split / route / reclaim notes" } })
        ctx.setStatus("Inserted P0 preset Route Annotation")
        return true
    }
    return false
}

function insertOverviewP0Preset(presetKind, ctx) {
    var presetConfig = ctx.presetConfigFor(presetKind)
    if (presetKind === "P0OverviewPresetHeader") {
        ctx.addPresetComponent("P0 Overview Header", "HyIndustrialOverviewHeaderSection", presetConfig.title, "#35b8ff", {
            x: 56,
            y: 36,
            width: 1140,
            height: 96,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0",
                subtitle: presetConfig.subtitle
            }
        })
        ctx.addPresetComponent("P0 Overview Header", "TextLabel", "Overview Header Note", "#70b8ff", {
            x: 1232,
            y: 54,
            width: 360,
            height: 54,
            properties: { text: presetConfig.subtitle }
        })
        ctx.setStatus("Inserted P0 overview preset Header")
        return true
    }
    if (presetKind === "P0OverviewPresetKpiBand") {
        ctx.addPresetComponent("P0 Overview KPI Band", "HyIndustrialOverviewKpiBand", presetConfig.title, "#2ec5ff", {
            x: 64,
            y: 152,
            width: 928,
            height: 118,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0"
            }
        })
        ctx.addPresetComponent("P0 Overview KPI Band", "TextLabel", "KPI Band Note", "#70b8ff", {
            x: 68,
            y: 278,
            width: 460,
            height: 32,
            properties: { text: presetConfig.note }
        })
        ctx.setStatus("Inserted P0 overview preset KPI Band")
        return true
    }
    if (presetKind === "P0OverviewPresetAreaMatrix") {
        ctx.addPresetComponent("P0 Overview Area Matrix", "HyIndustrialOverviewMainRegion", presetConfig.title, "#2f93ff", {
            x: 64,
            y: 304,
            width: 1310,
            height: 520,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0"
            }
        })
        ctx.addPresetComponent("P0 Overview Area Matrix", "TextLabel", "Area Matrix Note", "#70b8ff", {
            x: 94,
            y: 520,
            width: 548,
            height: 34,
            properties: { text: presetConfig.note }
        })
        ctx.setStatus("Inserted P0 overview preset Area Matrix")
        return true
    }
    if (presetKind === "P0OverviewPresetAlertRail") {
        ctx.addPresetComponent("P0 Overview Alert Rail", "HyIndustrialOverviewSummaryRail", "Dispatch Rail", "#46d0c7", {
            x: 1408,
            y: 304,
            width: 326,
            height: 520,
            properties: {
                libraryCategory: "P0 Overview Presets",
                templateVariant: "overview-p0"
            }
        })
        ctx.addPresetComponent("P0 Overview Alert Rail", "TextLabel", "Alert Rail Note", "#70b8ff", {
            x: 1416,
            y: 836,
            width: 308,
            height: 34,
            properties: { text: presetConfig.note }
        })
        ctx.setStatus("Inserted P0 overview preset Alert Rail")
        return true
    }
    return false
}

function insertVideoP0Preset(presetKind, ctx) {
    var presetConfig = ctx.presetConfigFor(presetKind)
    if (presetKind === "P0VideoPresetHeader") {
        ctx.addPresetComponent("P0 Video Header", "IndustrialPageHeader", presetConfig.title, "#5d9fff", {
            x: 56,
            y: 40,
            width: 1080,
            height: 96,
            properties: {
                subtitle: presetConfig.subtitle,
                templateVariant: "video-p0"
            }
        })
        ctx.addPresetComponent("P0 Video Header", "TextLabel", "Video Header Note", "#70b8ff", {
            x: 1180,
            y: 56,
            width: 420,
            height: 44,
            properties: { text: presetConfig.subtitle }
        })
        ctx.setStatus("Inserted P0 video preset Header")
        return true
    }
    if (presetKind === "P0VideoPresetWall") {
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-01", "#5d9fff", { x: 92, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-02", "#5d9fff", { x: 466, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-03", "#5d9fff", { x: 840, y: 192, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-04", "#5d9fff", { x: 92, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-05", "#5d9fff", { x: 466, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "HyIndustrialVideoTile", "Cam-06", "#5d9fff", { x: 840, y: 420, width: 356, height: 210, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Wall", "TextLabel", "Video Wall Note", "#70b8ff", { x: 102, y: 646, width: 320, height: 34, properties: { text: presetConfig.note } })
        ctx.setStatus("Inserted P0 video preset Wall")
        return true
    }
    if (presetKind === "P0VideoPresetRail") {
        ctx.addPresetComponent("P0 Video Rail", "HyIndustrialSideStatusPanel", presetConfig.title, "#42d0c4", { x: 1276, y: 192, width: 432, height: 236, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Rail", "HyIndustrialEventList", "Event Queue", "#ffb347", { x: 1276, y: 446, width: 432, height: 160, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Rail", "IndustrialAlarmTable", "Alarm Verification", "#ffb347", { x: 1276, y: 622, width: 432, height: 188, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Rail", "TextLabel", "Operations Rail Note", "#70b8ff", { x: 1286, y: 828, width: 332, height: 34, properties: { text: presetConfig.note } })
        ctx.setStatus("Inserted P0 video preset Rail")
        return true
    }
    if (presetKind === "P0VideoPresetBand") {
        ctx.addPresetComponent("P0 Video Band", "IndustrialSummaryStrip", presetConfig.title, "#2cc8a0", { x: 92, y: 906, width: 1616, height: 96, properties: { templateVariant: "video-p0" } })
        ctx.addPresetComponent("P0 Video Band", "TextLabel", "Joint Band Note", "#70b8ff", { x: 106, y: 874, width: 380, height: 28, properties: { text: presetConfig.note } })
        ctx.setStatus("Inserted P0 video preset Band")
        return true
    }
    return false
}
