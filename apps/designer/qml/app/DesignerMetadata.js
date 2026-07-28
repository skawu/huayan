.pragma library

import "DesignerCatalogs.js" as Catalogs

// 设计器元数据 / 资产 / 控件种类解析的纯函数集合，从 HyDesignerWindow.qml 主壳抽离，
// 降低主壳体量。配合 T6-1（拆分 HyDesignerWindow.qml）。
// 仅依赖入参与 Catalogs 常量，不引用任何窗口级状态，可安全作为 .pragma library 复用。

function slugify(text) {
    return text.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "")
}

function assetRelativePath(fileName) {
    var devices = ["dev_camera.svg", "dev_silo.svg", "dev_motor.svg", "dev_crusher.svg",
        "dev_fan.svg", "dev_valve.svg", "dev_pump.svg", "dev_conveyor.svg", "dev_sensor.svg", "dev_gauge.svg"]
    var processIcons = ["proc_flow_arrow.svg", "proc_divider.svg", "proc_connector.svg"]
    var icons = ["ic_alarm.svg", "ic_alarm_ack.svg", "ic_device_online.svg", "ic_device_offline.svg",
        "ic_status_normal.svg", "ic_status_abnormal.svg", "ic_play.svg", "ic_pause.svg",
        "ic_video.svg", "ic_trend.svg", "ic_history.svg", "ic_settings.svg",
        "ic_user.svg", "ic_project.svg", "ic_save.svg", "ic_open.svg",
        "ic_refresh.svg", "ic_search.svg", "ic_zoom_in.svg", "ic_zoom_out.svg"]
    var placeholders = ["ph_video.svg", "ph_trend_bg.svg", "ph_no_data.svg", "ph_empty_alarm.svg", "ph_empty_page.svg"]
    var backgrounds = ["bg_dark_panel.svg", "bg_card_texture.svg", "bg_monitor_deco.svg"]
    if (devices.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/devices/" + fileName
    if (processIcons.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/process/" + fileName
    if (icons.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/icons/" + fileName
    if (placeholders.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/placeholders/" + fileName
    if (backgrounds.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/backgrounds/" + fileName
    return "qrc:/assets/primitives/devices/" + fileName
}

function kindDefaultIconFile(kind) {
    switch (kind) {
    case "Conveyor":
    case "IndustrialConveyorSegment":
        return "dev_conveyor.svg"
    case "Silo":
    case "IndustrialSiloUnit":
    case "Tank":
        return "dev_silo.svg"
    case "EquipmentBlock":
    case "IndustrialEquipmentBlock":
        return "dev_crusher.svg"
    case "Feeder":
        return "dev_conveyor.svg"
    case "FlowConnector":
    case "IndustrialFlowConnector":
        return "proc_flow_arrow.svg"
    case "StatusLight":
    case "IndustrialStatusLight":
    case "Indicator":
    case "IndustrialIndicator":
    case "StatusCard":
    case "IndustrialStatusCard":
        return "ic_status_normal.svg"
    case "Pump":
        return "dev_pump.svg"
    case "Valve":
        return "dev_valve.svg"
    case "Motor":
        return "dev_motor.svg"
    case "Gauge":
    case "MetricCard":
    case "IndustrialMetricCard":
        return "dev_gauge.svg"
    case "TrendPanel":
    case "IndustrialTrendPanel":
    case "TrendChart":
        return "proc_flow_arrow.svg"
    case "EventTable":
    case "IndustrialAlarmTable":
    case "IndustrialEventList":
        return "ic_alarm.svg"
    case "IndustrialActionEntry":
        return "proc_flow_arrow.svg"
    case "IndustrialLabeledValue":
        return "dev_gauge.svg"
    case "VideoTile":
    case "IndustrialVideoTile":
        return "ph_video.svg"
    case "PageHeader":
    case "IndustrialPageHeader":
    case "SummaryStrip":
    case "IndustrialSummaryStrip":
    case "SideStatusPanel":
    case "IndustrialSideStatusPanel":
    case "RegionPanel":
    case "IndustrialRegionPanel":
        return "proc_divider.svg"
    default:
        return ""
    }
}

function kindDefaultSize(kind) {
    switch (kind) {
    case "PageHeader":
    case "IndustrialPageHeader":
        return { width: 520, height: 96 }
    case "SummaryStrip":
    case "IndustrialSummaryStrip":
        return { width: 420, height: 86 }
    case "RegionPanel":
    case "IndustrialRegionPanel":
        return { width: 340, height: 180 }
    case "MetricCard":
    case "IndustrialMetricCard":
    case "StatusCard":
    case "IndustrialStatusCard":
        return { width: 220, height: 116 }
    case "EventTable":
    case "IndustrialAlarmTable":
    case "IndustrialEventList":
        return { width: 420, height: 160 }
    case "TrendPanel":
    case "IndustrialTrendPanel":
        return { width: 300, height: 170 }
    case "IndustrialActionEntry":
        return { width: 220, height: 100 }
    case "IndustrialLabeledValue":
        return { width: 280, height: 66 }
    case "SideStatusPanel":
    case "IndustrialSideStatusPanel":
        return { width: 280, height: 240 }
    case "VideoTile":
    case "IndustrialVideoTile":
        return { width: 280, height: 180 }
    case "Conveyor":
    case "IndustrialConveyorSegment":
        return { width: 220, height: 72 }
    case "Silo":
    case "IndustrialSiloUnit":
        return { width: 160, height: 210 }
    case "EquipmentBlock":
    case "IndustrialEquipmentBlock":
        return { width: 180, height: 116 }
    case "FlowConnector":
    case "IndustrialFlowConnector":
        return { width: 170, height: 56 }
    case "StatusLight":
    case "IndustrialStatusLight":
        return { width: 80, height: 80 }
    case "AssetIcon":
        return { width: 132, height: 108 }
    default:
        return { width: 140, height: 92 }
    }
}

function templateMeta(templateKey) {
    var catalog = Catalogs.templateCatalog()
    for (var i = 0; i < catalog.length; ++i) {
        if (catalog[i].key === templateKey) {
            return catalog[i]
        }
    }
    return catalog[0]
}

function templateLabel(templateKey) {
    return templateMeta(templateKey).label
}

function assetAccent(assetCategory) {
    if (assetCategory.indexOf("Video") >= 0 || assetCategory.indexOf("Camera") >= 0) return "#59a8ff"
    if (assetCategory.indexOf("Warning") >= 0 || assetCategory.indexOf("Alarm") >= 0) return "#ffb54a"
    if (assetCategory.indexOf("Motor") >= 0 || assetCategory.indexOf("Pump") >= 0) return "#44d6b3"
    return "#4bb7ff"
}

function isOverviewP0LibraryCategory(categoryName) {
    return categoryName === "P0 Overview Presets"
            || categoryName === "Overview Header"
            || categoryName === "KPI / Summary"
            || categoryName === "Monitoring Blocks"
            || categoryName === "Status / Alarm Rails"
            || categoryName === "Summary Strip"
}

function isVideoP0LibraryCategory(categoryName) {
    return categoryName === "P0 Video Presets"
            || categoryName === "Video Header"
            || categoryName === "Video Wall"
            || categoryName === "Monitor Summary"
            || categoryName === "Alarm / Event"
            || categoryName === "Joint Monitor Strip"
}

function isProcessP0LibraryCategory(categoryName) {
    return categoryName === "P0 Presets"
            || categoryName === "Main Conveyor"
            || categoryName === "Drive End / Tail End"
            || categoryName === "Crusher Unit"
            || categoryName === "Feeder Unit"
            || categoryName === "Transfer Chute"
            || categoryName === "Storage Bin"
            || categoryName === "Route Marker"
            || categoryName === "Local Annotation"
}

function isOverviewP0AssetCategory(categoryName) {
    return categoryName === "Overview Signals"
            || categoryName === "Overview Alerts"
}

function isProcessP0AssetCategory(categoryName) {
    return categoryName === "Conveying Mainline"
            || categoryName === "Transfer / Chute"
            || categoryName === "Storage"
            || categoryName === "Crushing / Feeding"
            || categoryName === "Route Status"
}

function isVideoP0AssetCategory(categoryName) {
    return categoryName === "Video & Monitoring"
            || categoryName === "Video Operations"
}

function isMetadataDrivenKind(kind) {
    return kind === "IndustrialConveyorSegment"
            || kind === "IndustrialEquipmentBlock"
            || kind === "IndustrialSiloUnit"
            || kind === "IndustrialVideoTile"
            || kind === "IndustrialMetricCard"
            || kind === "IndustrialAlarmTable"
            || kind === "IndustrialActionEntry"
            || kind === "IndustrialLabeledValue"
}

function normalizeMetadataCategory(categoryName) {
    if (categoryName === "KPI / Summary" || categoryName === "Summary Strip" || categoryName === "Data Pair" || categoryName === "数据展示") return "数据展示"
    if (categoryName === "Monitoring Blocks" || categoryName === "状态反馈") return "状态反馈"
    if (categoryName === "Action / Command" || categoryName === "操作入口") return "操作入口"
    if (categoryName === "Alarm / Event" || categoryName === "告警/列表") return "告警/列表"
    if (categoryName === "Video Wall" || categoryName === "视频/监控") return "视频/监控"
    if (categoryName === "Main Conveyor" || categoryName === "Crusher Unit" || categoryName === "Storage Bin" || categoryName === "Transfer Chute" || categoryName === "Route Marker" || categoryName === "工业设备") return "工业设备"
    return categoryName
}

function metadataFill(categoryName) {
    categoryName = normalizeMetadataCategory(categoryName)
    if (categoryName === "Main Conveyor") return "#4ed4bf"
    if (categoryName === "Crusher Unit") return "#ff9966"
    if (categoryName === "Storage Bin") return "#5dc6ff"
    if (categoryName === "Video Wall") return "#5d9fff"
    if (categoryName === "KPI / Summary") return "#2ec5ff"
    if (categoryName === "Alarm / Event") return "#ffb347"
    if (categoryName === "数据展示") return "#2ec5ff"
    if (categoryName === "状态反馈") return "#2fd6a7"
    if (categoryName === "操作入口") return "#24c996"
    if (categoryName === "告警/列表") return "#ffb347"
    if (categoryName === "视频/监控") return "#5d9fff"
    if (categoryName === "工业设备") return "#4ed4bf"
    return "#4eb2ff"
}

function metadataDetail(entry) {
    return entry.designerGroup + " | " + entry.runtimeEntry
}

function metadataFieldGroupLabel(groupKey) {
    if (groupKey === "text") return "文本"
    if (groupKey === "layout") return "布局"
    if (groupKey === "status") return "状态"
    if (groupKey === "action") return "动作"
    return "基础"
}

function metadataFieldLabel(fieldName) {
    var labels = ({
        "title": "标题",
        "label": "标签",
        "value": "值",
        "unit": "单位",
        "hint": "提示",
        "statusText": "状态文本",
        "status": "状态",
        "severity": "严重级别",
        "subtitle": "副标题",
        "sectionTag": "分区标签",
        "actionId": "动作ID",
        "actionName": "动作名称",
        "cardWidth": "卡片宽度",
        "cardHeight": "卡片高度",
        "cardSpacing": "卡片间距",
        "items": "条目列表",
        "rows": "行数据",
        "trend": "趋势",
        "emphasis": "强调",
        "summaryValue": "摘要值",
        "summaryLabel": "摘要标签"
    })
    return labels[fieldName] ? labels[fieldName] : fieldName
}

function metadataDisplayLabel(fieldName) {
    return metadataFieldLabel(fieldName)
}
