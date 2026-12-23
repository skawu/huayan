#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>

#include <map>
#include <optional>
#include <set>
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
    std::string version;
    std::string contentSha256; // verified package definition; empty for bootstrap only
};

// Kit 是层级复用资产：除组件清单外，必须携带版本、组件钉定版本和
// 标签/告警/趋势模板。Designer 投影不得把这些语义截断成平铺 id 列表
//（HY-ARCH-MODEL-DESIGN-001 §16.4：Kit 聚合版本化资产引用）。
struct DesignerKitTagTemplate {
    std::string id;
    std::string name;
    std::string valueType;
    std::string unit;
};

struct DesignerKitCatalogItem {
    std::string id;
    std::string name;
    std::string version;
    std::string industry;
    std::string scenario;
    std::string description;
    std::vector<std::string> componentIds;
    std::vector<std::string> componentVersions;  // 与 componentIds 一一对应；空串表示未钉定
    std::vector<DesignerKitTagTemplate> tagTemplates;
    std::vector<std::string> alarmRules;
    std::vector<std::string> trendConfigs;
    std::string contentSha256;
};

struct DesignerComponentBindingModel {
    std::string sourceRef;
    std::string targetProperty;
};

struct DesignerComponentCatalogItem {
    std::string id;
    std::string version;  // 组件定义版本：落位 sourceVersion 钉定与变更影响的权威来源
    std::string type;
    std::string name;
    std::string category;
    std::string description;
    std::string designerEntryUri;
    std::string runtimeEntryUri;
    int defaultWidth{160};
    int defaultHeight{100};
    std::vector<DesignerComponentBindingModel> bindingModels;  // 模型驱动绑定（sourceRef -> targetProperty）
    // Present only when the exact package definition supplied the property list.
    std::optional<std::vector<std::string>> bindablePropertyIds;
    std::string contentSha256;
    // In-memory metadata projection input from the same verified definition.
    // No filesystem lookup or persisted second asset definition.
    std::string verifiedDefinitionJson;
};

struct DesignerAssetCatalogSnapshot {
    std::vector<DesignerTemplateCatalogItem> templates;
    std::vector<DesignerKitCatalogItem> kits;
    std::vector<DesignerComponentCatalogItem> components;
};

// Only for verified package projections, never bootstrap. Retain the original
// order of distinct identities; byte-identical copies are one definition.
// Conflicting digests for the same id/version invalidate every copy, including
// a third copy matching either of the conflicting definitions.
template<class Item>
[[nodiscard]] inline std::vector<std::pair<std::string, std::string>>
collapseVerifiedCatalogEntries(std::vector<Item>& entries)
{
    using Key = std::pair<std::string, std::string>;
    std::map<Key, std::string> digests;
    std::set<Key> conflicts;
    std::set<Key> emitted;
    for (const auto& entry : entries) {
        if (entry.id.empty() || entry.version.empty() || entry.contentSha256.empty())
            continue;
        const Key key{entry.id, entry.version};
        const auto [it, inserted] = digests.emplace(key, entry.contentSha256);
        if (!inserted && it->second != entry.contentSha256)
            conflicts.insert(key);
    }
    std::erase_if(entries, [&](const Item& entry) {
        const Key key{entry.id, entry.version};
        if (entry.id.empty() || entry.version.empty() || entry.contentSha256.empty()
            || conflicts.contains(key))
            return true;
        return !emitted.insert(key).second;
    });
    return {conflicts.begin(), conflicts.end()};
}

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
        item.version = kit.version.value;
        item.industry = kit.industry;
        item.scenario = kit.scenario;
        item.description = kit.description;
        for (const auto& component : kit.components) {
            item.componentIds.push_back(component.id.value);
            item.componentVersions.push_back(component.version.value);
        }
        for (const auto& tag : kit.tagTemplates) {
            item.tagTemplates.push_back(DesignerKitTagTemplate{
                tag.id, tag.name,
                std::string(domain::assets::toString(tag.dataType)), tag.unit});
        }
        item.alarmRules = kit.alarmRules;
        item.trendConfigs = kit.trendConfigs;
        snapshot.kits.push_back(std::move(item));
    }

    for (const auto& component : registry.components()) {
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = component.id.value,
            .version = component.version.value,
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
