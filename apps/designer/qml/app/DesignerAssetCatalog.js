.pragma library

function builtinTemplates() {
    return [
        {
            id: "template.pump-station.overview",
            assetId: "template.pump-station.overview",
            key: "pump-station-overview",
            templateType: "pump-station-overview",
            name: "泵站监控总览模板",
            label: "泵站监控总览模板",
            shortLabel: "泵站总览",
            industry: "煤矿",
            scenario: "泵站监控",
            description: "包含泵设备、压力/流量指标、告警和趋势入口的工业模板。",
            requiredKits: ["kit.pump-station.monitoring"],
            source: "builtin-industrial-assets"
        },
        {
            id: "template.industrial.overview-p0",
            assetId: "template.industrial.overview-p0",
            key: "overview-p0",
            templateType: "overview-p0",
            name: "工业集控总览模板",
            label: "工业集控总览模板",
            shortLabel: "集控总览",
            industry: "通用工业",
            scenario: "集控总览",
            description: "适合生产总览、KPI、设备状态和告警摘要的 P0 页面。",
            requiredKits: ["kit.alarm.basic", "kit.trend.basic"],
            source: "fallback-designer-assets"
        },
        {
            id: "template.industrial.process-p0",
            assetId: "template.industrial.process-p0",
            key: "process-p0",
            templateType: "process-p0",
            name: "主运输工艺模板",
            label: "主运输工艺模板",
            shortLabel: "主运输",
            industry: "煤矿",
            scenario: "主运输",
            description: "适合皮带、转载、破碎、料仓等流程设备状态展示。",
            requiredKits: ["kit.conveyor.monitoring"],
            source: "fallback-designer-assets"
        },
        {
            id: "template.industrial.video-p0",
            assetId: "template.industrial.video-p0",
            key: "video-p0",
            templateType: "video-p0",
            name: "视频联动监控模板",
            label: "视频联动监控模板",
            shortLabel: "视频联动",
            industry: "通用工业",
            scenario: "视频联动",
            description: "适合视频墙、告警联动、设备状态侧栏和操作确认。",
            requiredKits: ["kit.video.linkage"],
            source: "fallback-designer-assets"
        }
    ]
}

function builtinKits() {
    return [
        {
            id: "kit.pump-station.monitoring",
            assetId: "kit.pump-station.monitoring",
            name: "泵站监控套件",
            scenario: "泵站监控",
            description: "泵、指标卡片、运行/故障/压力/流量变量模板。",
            source: "builtin-industrial-assets"
        },
        {
            id: "kit.conveyor.monitoring",
            assetId: "kit.conveyor.monitoring",
            name: "主运输监控套件",
            scenario: "主运输",
            description: "皮带、驱动、速度、电流、跑偏、联锁和告警能力。",
            source: "fallback-designer-assets"
        },
        {
            id: "kit.video.linkage",
            assetId: "kit.video.linkage",
            name: "视频联动套件",
            scenario: "视频联动",
            description: "视频画面、事件队列、告警确认和设备联动入口。",
            source: "fallback-designer-assets"
        }
    ]
}

function builtinComponents() {
    return [
        {
            id: "component.industrial.metric-card",
            assetId: "component.industrial.metric-card",
            type: "IndustrialMetricCard",
            name: "工业指标卡片",
            displayName: "工业指标卡片",
            category: "数据组件",
            description: "用于显示压力、流量、电流等工业测点，支持变量绑定。",
            defaultSize: { width: 240, height: 120 },
            runtimeEntryUri: "qrc:/huayan/runtime/components/IndustrialMetricCardRuntime.qml",
            designerEntryUri: "qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml",
            fromAssetCatalog: true,
            source: "builtin-industrial-assets"
        },
        {
            id: "component.industrial.pump",
            assetId: "component.industrial.pump",
            type: "IndustrialPump",
            name: "工业泵",
            displayName: "工业泵",
            category: "设备组件",
            description: "用于泵站、排水、供液等场景的泵设备组件，支持运行、故障和启停动作。",
            defaultSize: { width: 220, height: 150 },
            runtimeEntryUri: "qrc:/huayan/runtime/components/IndustrialPumpRuntime.qml",
            designerEntryUri: "qrc:/huayan/designer/components/IndustrialPumpPreview.qml",
            fromAssetCatalog: true,
            source: "builtin-industrial-assets"
        }
    ]
}

function snapshot() {
    return {
        templates: builtinTemplates(),
        kits: builtinKits(),
        components: builtinComponents()
    }
}
