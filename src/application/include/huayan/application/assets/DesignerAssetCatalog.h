#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>

#include <string>
#include <utility>
#include <vector>


namespace huayan::application::assets {

struct DesignerTemplateCatalogItem {
    std::string id;
    std::string name;
    std::string industry;
    std::string scenario;
    std::string description;
    std::string kind;
    int width{1920};
    int height{1080};
    std::string key;                              // 模板键（供 DesignerAssetTemplateFactory 查表），缺省由 id 推导
    std::vector<std::string> requiredKits;        // 模板依赖的套件 id 列表（供新建工程启用套件）
};

struct DesignerKitCatalogItem {
    std::string id;
    std::string name;
    std::string industry;
    std::string scenario;
    std::string description;
    std::vector<std::string> componentIds;
};

struct DesignerComponentBindingModel {
    std::string sourceRef;
    std::string targetProperty;
};

struct DesignerComponentCatalogItem {
    std::string id;
    std::string type;
    std::string name;
    std::string category;
    std::string description;
    std::string designerEntryUri;
    std::string runtimeEntryUri;
    int defaultWidth{160};
    int defaultHeight{100};
    std::vector<DesignerComponentBindingModel> bindingModels;  // 模型驱动绑定（sourceRef -> targetProperty）
};

struct DesignerAssetCatalogSnapshot {
    std::vector<DesignerTemplateCatalogItem> templates;
    std::vector<DesignerKitCatalogItem> kits;
    std::vector<DesignerComponentCatalogItem> components;
};

[[nodiscard]] inline DesignerAssetCatalogSnapshot makeDesignerAssetCatalogSnapshot(const AssetRegistry& registry)
{
    DesignerAssetCatalogSnapshot snapshot;

    for (const auto& templ : registry.templates()) {
        snapshot.templates.push_back(DesignerTemplateCatalogItem{
            .id = templ.id.value,
            .name = templ.name,
            .industry = templ.industry,
            .scenario = templ.scenario,
            .description = templ.description,
            .kind = std::string{domain::assets::toString(templ.kind)},
            .width = templ.resolution.width,
            .height = templ.resolution.height,
        });
    }

    for (const auto& kit : registry.kits()) {
        DesignerKitCatalogItem item;
        item.id = kit.id.value;
        item.name = kit.name;
        item.industry = kit.industry;
        item.scenario = kit.scenario;
        item.description = kit.description;
        for (const auto& component : kit.components) {
            item.componentIds.push_back(component.id.value);
        }
        snapshot.kits.push_back(std::move(item));
    }

    for (const auto& component : registry.components()) {
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = component.id.value,
            .type = component.type,
            .name = component.name,
            .category = component.category,
            .description = component.description,
            .designerEntryUri = component.designerEntryUri,
            .runtimeEntryUri = component.runtimeEntryUri,
            .defaultWidth = component.defaultSize.width,
            .defaultHeight = component.defaultSize.height,
        });
    }

    return snapshot;
}

[[nodiscard]] inline DesignerAssetCatalogSnapshot makeBuiltinDesignerAssetCatalogSnapshot()
{
    const auto registry = makeBuiltinIndustrialAssetRegistry();
    return makeDesignerAssetCatalogSnapshot(registry);
}

}  // namespace huayan::application::assets
