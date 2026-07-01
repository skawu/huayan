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
            id: "template.conveyor.overview",
            assetId: "template.conveyor.overview",
            key: "conveyor-overview",
            templateType: "process-p0",
            name: "主运输皮带机总览模板",
            label: "主运输皮带机总览模板",
            shortLabel: "主运输",
            industry: "煤矿",
            scenario: "主运输",
            description: "包含皮带机驱动部、滚筒、托辊、皮带、安全联锁、告警和趋势入口的工业模板。",
            requiredKits: ["kit.conveyor.monitoring"],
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
            description: "皮带、驱动、滚筒、托辊、速度、电流、跑偏、急停联锁和告警能力。",
            source: "builtin-industrial-assets"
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

function conveyorComponent(id, type, name, category, description, width, height) {
    return {
        id: id,
        assetId: id,
        type: type,
        name: name,
        displayName: name,
        category: category,
        description: description,
        defaultSize: { width: width, height: height },
        runtimeEntryUri: "qrc:/runtime/qml/components/process/IndustrialEquipmentBlock.qml",
        designerEntryUri: "qrc:/designer/qml/components/DesignerInfoCard.qml",
        fromAssetCatalog: true,
        source: "builtin-industrial-assets"
    }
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
        },
        conveyorComponent("component.conveyor.motor", "ConveyorMotor", "皮带机驱动电机", "设备组件/主运输/驱动部", "用于皮带机驱动部的电机组件，支持运行、电流、温度、振动和启停动作绑定。", 180, 120),
        conveyorComponent("component.conveyor.reducer", "ConveyorReducer", "皮带机减速机", "设备组件/主运输/驱动部", "用于皮带机驱动部的减速机组件，支持油温、振动、故障和检修状态绑定。", 160, 120),
        conveyorComponent("component.conveyor.coupling", "ConveyorCoupling", "皮带机联轴器", "设备组件/主运输/驱动部", "用于表达电机、减速机与驱动滚筒轴之间机械连接关系的联轴器或液力耦合器组件。", 120, 80),
        conveyorComponent("component.conveyor.drive-pulley", "ConveyorDrivePulley", "皮带机驱动滚筒", "设备组件/主运输/滚筒部", "用于皮带机头部驱动和皮带回转的驱动滚筒组件。", 160, 120),
        conveyorComponent("component.conveyor.tail-pulley", "ConveyorTailPulley", "皮带机尾部改向滚筒", "设备组件/主运输/滚筒部", "用于皮带机尾部回转、改向和张紧关系表达的尾部滚筒组件。", 150, 110),
        conveyorComponent("component.conveyor.trough-idler", "ConveyorTroughIdler", "皮带机槽型托辊组", "设备组件/主运输/托辊部", "用于支撑上皮带和物料承载面的槽型托辊组组件。", 140, 90),
        conveyorComponent("component.conveyor.return-idler", "ConveyorReturnIdler", "皮带机回程托辊", "设备组件/主运输/托辊部", "用于支撑下回程皮带的回程托辊组件。", 130, 70),
        conveyorComponent("component.conveyor.upper-belt", "ConveyorUpperBelt", "皮带机上皮带", "设备组件/主运输/皮带部", "用于表达承载煤流或物料的上皮带组件。", 320, 60),
        conveyorComponent("component.conveyor.return-belt", "ConveyorReturnBelt", "皮带机回程皮带", "设备组件/主运输/皮带部", "用于表达下部回程带和皮带闭环关系的回程皮带组件。", 320, 48),
        conveyorComponent("component.conveyor.main-frame", "ConveyorMainFrame", "皮带机主机架", "设备组件/主运输/机架部", "用于表达皮带机主梁、横梁和斜撑结构的主机架组件。", 360, 120),
        conveyorComponent("component.conveyor.leg-set", "ConveyorLegSet", "皮带机支腿组", "设备组件/主运输/机架部", "用于表达皮带机支撑腿、横撑和落地支撑关系的支腿组组件。", 120, 140),
        conveyorComponent("component.conveyor.foundation", "ConveyorFoundation", "皮带机基础座", "设备组件/主运输/机架部", "用于表达皮带机设备基础、地脚座和安装落地关系的基础座组件。", 160, 60),
        conveyorComponent("component.conveyor.guard-rail", "ConveyorGuardRail", "皮带机护栏", "设备组件/主运输/安全部", "用于表达皮带机沿线检修护栏和安全隔离结构的护栏组件。", 260, 100),
        conveyorComponent("component.conveyor.emergency-pull-rope", "ConveyorEmergencyPullRope", "皮带机急停拉绳", "设备组件/主运输/安全部", "用于表达皮带机沿线急停拉绳、停机联锁和安全触发关系的组件。", 280, 40),
        conveyorComponent("component.conveyor.pull-switch", "ConveyorPullSwitch", "皮带机拉绳开关", "设备组件/主运输/安全部", "用于表达皮带机沿线拉绳开关、急停触点和安全联锁状态的组件。", 120, 90)
    ]
}

function snapshot() {
    return {
        templates: builtinTemplates(),
        kits: builtinKits(),
        components: builtinComponents()
    }
}
