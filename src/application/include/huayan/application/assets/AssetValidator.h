#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/domain/assets/Asset.h>

#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace huayan::application::assets {

struct AssetValidationIssue {
    std::string code;
    std::string message;
    std::string assetId;
};

struct AssetValidationResult {
    std::vector<AssetValidationIssue> issues;

    [[nodiscard]] bool ok() const noexcept
    {
        return issues.empty();
    }

    void add(std::string code, std::string message, std::string assetId = {})
    {
        issues.push_back(AssetValidationIssue{std::move(code), std::move(message), std::move(assetId)});
    }
};

class AssetValidator {
public:
    [[nodiscard]] AssetValidationResult validateComponent(
        const domain::assets::ComponentDefinition& component) const
    {
        AssetValidationResult result;
        if (component.id.empty()) {
            result.add("component.id.empty", "component id must not be empty");
        }
        if (component.type.empty()) {
            result.add("component.type.empty", "component type must not be empty", component.id.value);
        }
        if (component.name.empty()) {
            result.add("component.name.empty", "component name must not be empty", component.id.value);
        }
        if (component.version.empty()) {
            result.add("component.version.empty", "component version must not be empty", component.id.value);
        }
        if (component.runtimeEntryUri.empty()) {
            result.add("component.runtimeEntryUri.empty",
                       "runtimeEntryUri must not be empty",
                       component.id.value);
        }
        if (component.defaultSize.width <= 0 || component.defaultSize.height <= 0) {
            result.add("component.defaultSize.invalid",
                       "default size must be positive",
                       component.id.value);
        }
        return result;
    }

    /// Kit 校验只覆盖纯资产合同：身份、版本与 id + version 引用完整性。
    /// 对象类型、方法、状态机等模型语义不由资产层校验，也不由资产层定义。
    [[nodiscard]] AssetValidationResult validateKit(const domain::assets::KitDefinition& kit,
                                                     const AssetRegistry& registry) const
    {
        AssetValidationResult result;
        if (kit.id.empty()) {
            result.add("kit.id.empty", "kit id must not be empty");
        }
        if (kit.name.empty()) {
            result.add("kit.name.empty", "kit name must not be empty", kit.id.value);
        }
        if (kit.version.empty()) {
            result.add("kit.version.empty", "kit version must not be empty", kit.id.value);
        }

        std::unordered_set<std::string> componentRefs;
        for (const auto& component : kit.components) {
            if (component.id.empty()) {
                result.add("kit.component.id.empty",
                           "kit component reference id must not be empty",
                           kit.id.value);
                continue;
            }
            if (component.version.empty()) {
                result.add("kit.component.version.empty",
                           "kit component reference must pin an explicit version",
                           kit.id.value + ":" + component.id.value);
                continue;
            }
            if (!componentRefs.insert(component.id.value + "@" + component.version.value).second) {
                result.add("kit.component.duplicate",
                           "kit must not reference the same component id/version twice",
                           kit.id.value + ":" + component.id.value);
                continue;
            }
            const auto registered = registry.findComponent(component.id.value);
            if (!registered.has_value()) {
                result.add("kit.component.missing",
                           "kit references an unregistered component",
                           kit.id.value + ":" + component.id.value);
                continue;
            }
            if (registered->version.value != component.version.value) {
                result.add("kit.component.versionMismatch",
                           "kit component reference version does not match the registered component",
                           kit.id.value + ":" + component.id.value);
            }
        }
        return result;
    }

    [[nodiscard]] AssetValidationResult validateTemplate(
        const domain::assets::TemplateDefinition& templ,
        const AssetRegistry& registry) const
    {
        AssetValidationResult result;
        if (templ.id.empty()) {
            result.add("template.id.empty", "template id must not be empty");
        }
        if (templ.name.empty()) {
            result.add("template.name.empty", "template name must not be empty", templ.id.value);
        }
        if (templ.version.empty()) {
            result.add("template.version.empty", "template version must not be empty", templ.id.value);
        }
        if (templ.resolution.width <= 0 || templ.resolution.height <= 0) {
            result.add("template.resolution.invalid",
                       "template resolution must be positive",
                       templ.id.value);
        }
        if (templ.pages.empty()) {
            result.add("template.pages.empty", "template must contain at least one page", templ.id.value);
        }
        std::unordered_set<std::string> kitRefs;
        for (const auto& kit : templ.requiredKits) {
            if (kit.id.empty()) {
                result.add("template.kit.id.empty",
                           "template kit reference id must not be empty",
                           templ.id.value);
                continue;
            }
            if (kit.version.empty()) {
                result.add("template.kit.version.empty",
                           "template kit reference must pin an explicit version",
                           templ.id.value + ":" + kit.id.value);
                continue;
            }
            if (!kitRefs.insert(kit.id.value + "@" + kit.version.value).second) {
                result.add("template.kit.duplicate",
                           "template must not reference the same kit id/version twice",
                           templ.id.value + ":" + kit.id.value);
                continue;
            }
            const auto registered = registry.findKit(kit.id.value);
            if (!registered.has_value()) {
                result.add("template.kit.missing",
                           "template references an unregistered kit",
                           templ.id.value + ":" + kit.id.value);
                continue;
            }
            if (registered->version.value != kit.version.value) {
                result.add("template.kit.versionMismatch",
                           "template kit reference version does not match the registered kit",
                           templ.id.value + ":" + kit.id.value);
            }
        }
        for (const auto& page : templ.pages) {
            if (page.id.empty() || page.title.empty() || page.templateType.empty()) {
                result.add("template.page.invalid",
                           "template page id, title and templateType must be set",
                           templ.id.value);
            }
            std::unordered_set<std::string> starterRefs;
            for (const auto& item : page.starterItems) {
                if (item.id.empty()) {
                    result.add("template.page.component.id.empty",
                               "template page component reference id must not be empty",
                               templ.id.value + ":" + page.id);
                    continue;
                }
                if (item.version.empty()) {
                    result.add("template.page.component.version.empty",
                               "template page component reference must pin an explicit version",
                               templ.id.value + ":" + page.id + ":" + item.id.value);
                    continue;
                }
                if (!starterRefs.insert(item.id.value + "@" + item.version.value).second) {
                    result.add("template.page.component.duplicate",
                               "template page must not reference the same component id/version twice",
                               templ.id.value + ":" + page.id + ":" + item.id.value);
                    continue;
                }
                const auto registered = registry.findComponent(item.id.value);
                if (!registered.has_value()) {
                    result.add("template.page.component.missing",
                               "template page references an unregistered component",
                               templ.id.value + ":" + page.id + ":" + item.id.value);
                    continue;
                }
                if (registered->version.value != item.version.value) {
                    result.add("template.page.component.versionMismatch",
                               "template page component version does not match the registered component",
                               templ.id.value + ":" + page.id + ":" + item.id.value);
                }
            }
        }
        return result;
    }
};

}  // namespace huayan::application::assets
