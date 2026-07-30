#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/domain/assets/Asset.h>

namespace huayan::application::assets {

// Transitional bootstrap only. The canonical target is a validated, versioned
// built-in AssetPackage. New product assets must not be added as a second
// hard-coded catalog; this bootstrap remains until the package loader replaces it.

[[nodiscard]] inline domain::assets::ComponentDefinition makeIndustrialPumpComponent()
{
    using namespace domain::assets;

    ComponentDefinition component;
    component.id = AssetId{"component.industrial.pump"};
    component.type = "IndustrialPump";
    component.name = "工业泵";
    component.version = AssetVersion{"0.1.0"};
    component.category = "设备组件";
    component.description = "用于泵站、排水、供液等场景的泵设备运行组件。";
    component.defaultSize = CanvasSize{180, 120};
    component.designerEntryUri = "qrc:/huayan/designer/components/IndustrialPumpPreview.qml";
    component.runtimeEntryUri = "qrc:/huayan/runtime/components/IndustrialPumpRuntime.qml";
    component.editableProperties = {
        PropertyDefinition{"title", "标题", AssetValueType::String, "1# 水泵", {}, {}},
        PropertyDefinition{"unitName", "设备编号", AssetValueType::String, "P-01", {}, {}},
    };
    component.bindableProperties = {
        PropertyDefinition{"running", "运行状态", AssetValueType::Bool, {}, {}, {}},
        PropertyDefinition{"fault", "故障状态", AssetValueType::Bool, {}, {}, {}},
        PropertyDefinition{"pressure", "压力", AssetValueType::Double, {}, "MPa", {}},
        PropertyDefinition{"flow", "流量", AssetValueType::Double, {}, "m³/h", {}},
    };
    component.actions = {
        ActionDefinition{"start", "启动", "operator"},
        ActionDefinition{"stop", "停止", "operator"},
        ActionDefinition{"reset", "复位", "maintainer"},
    };
    return component;
}

[[nodiscard]] inline domain::assets::ComponentDefinition makeIndustrialMetricCardComponent()
{
    using namespace domain::assets;

    ComponentDefinition component;
    component.id = AssetId{"component.industrial.metric-card"};
    component.type = "IndustrialMetricCard";
    component.name = "工业指标卡片";
    component.version = AssetVersion{"0.1.0"};
    component.category = "数据组件";
    component.description = "用于显示产量、压力、流量、温度等关键运行指标。";
    component.defaultSize = CanvasSize{240, 120};
    component.designerEntryUri = "qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml";
    component.runtimeEntryUri = "qrc:/huayan/runtime/components/IndustrialMetricCardRuntime.qml";
    component.editableProperties = {
        PropertyDefinition{"title", "标题", AssetValueType::String, "实时压力", {}, {}},
        PropertyDefinition{"unit", "单位", AssetValueType::String, "MPa", {}, {}},
    };
    component.bindableProperties = {
        PropertyDefinition{"value", "实时值", AssetValueType::Double, {}, {}, {}},
        PropertyDefinition{"quality", "数据质量", AssetValueType::String, {}, {}, {}},
    };
    return component;
}

[[nodiscard]] inline domain::assets::KitDefinition makePumpStationMonitoringKit()
{
    using namespace domain::assets;

    KitDefinition kit;
    kit.id = AssetId{"kit.pump-station.monitoring"};
    kit.name = "泵站监控套件";
    kit.version = AssetVersion{"0.1.0"};
    kit.industry = "煤矿";
    kit.scenario = "泵站监控";
    kit.description = "面向井下泵站、供液泵站、排水泵站的设备状态、指标、告警和趋势基础套件。";
    kit.components = {
        AssetReference{AssetId{"component.industrial.pump"}, AssetVersion{"0.1.0"}},
        AssetReference{AssetId{"component.industrial.metric-card"}, AssetVersion{"0.1.0"}},
    };
    kit.tagTemplates = {
        TagTemplateDefinition{"pump.running", "泵运行状态", AssetValueType::Bool, {}},
        TagTemplateDefinition{"pump.fault", "泵故障状态", AssetValueType::Bool, {}},
        TagTemplateDefinition{"pump.pressure", "出口压力", AssetValueType::Double, "MPa"},
        TagTemplateDefinition{"pump.flow", "实时流量", AssetValueType::Double, "m³/h"},
    };
    kit.alarmRules = {"pump.fault.active", "pump.pressure.high", "pump.flow.low"};
    kit.trendConfigs = {"pump.pressure.trend", "pump.flow.trend"};
    kit.methods = {
        MethodDefinition{"start", "启动", "operator"},
        MethodDefinition{"stop", "停止", "operator"},
        MethodDefinition{"reset", "复位", "maintainer"},
    };
    kit.stateMachines = {
        StateMachineDefinition{
            "pump.operating",
            {"Stopped", "Starting", "Running", "Stopping", "Fault"},
        },
    };
    kit.objectTypes = {
        ObjectTypeDefinition{
            "objectType.industrial.pump",
            "工业泵",
            "40223:Pumps",
            {
                VariableDefinition{"running", "bool"},
                VariableDefinition{"fault", "bool"},
                VariableDefinition{"pressure", "double"},
                VariableDefinition{"flow", "double"},
            },
            {
                MethodDefinition{"start", "启动", "operator"},
                MethodDefinition{"stop", "停止", "operator"},
                MethodDefinition{"reset", "复位", "maintainer"},
            },
            "pump.operating",
        },
    };
    return kit;
}

[[nodiscard]] inline domain::assets::TemplateDefinition makePumpStationOverviewTemplate()
{
    using namespace domain::assets;

    TemplateDefinition templ;
    templ.id = AssetId{"template.pump-station.overview"};
    templ.name = "泵站监控总览模板";
    templ.version = AssetVersion{"0.1.0"};
    templ.kind = TemplateKind::Project;
    templ.industry = "煤矿";
    templ.scenario = "泵站监控";
    templ.description = "用于快速创建泵站设备状态、关键指标、告警和趋势总览页面。";
    templ.resolution = CanvasSize{1920, 1080};
    templ.requiredKits = {
        AssetReference{AssetId{"kit.pump-station.monitoring"}, AssetVersion{"0.1.0"}},
    };
    templ.pages = {
        TemplatePageDefinition{
            "page-pump-station-overview",
            "泵站监控总览",
            "overview-p0",
            {
                AssetReference{AssetId{"component.industrial.metric-card"}, AssetVersion{"0.1.0"}},
                AssetReference{AssetId{"component.industrial.pump"}, AssetVersion{"0.1.0"}},
            },
        },
    };
    return templ;
}

inline void registerBuiltinIndustrialAssets(AssetRegistry& registry)
{
    registry.registerComponent(makeIndustrialPumpComponent());
    registry.registerComponent(makeIndustrialMetricCardComponent());
    registry.registerKit(makePumpStationMonitoringKit());
    registry.registerTemplate(makePumpStationOverviewTemplate());
}

[[nodiscard]] inline AssetRegistry makeBuiltinIndustrialAssetRegistry()
{
    AssetRegistry registry;
    registerBuiltinIndustrialAssets(registry);
    return registry;
}

}  // namespace huayan::application::assets
