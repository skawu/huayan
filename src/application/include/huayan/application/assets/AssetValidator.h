#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/domain/assets/Asset.h>

#include <string>
#include <string_view>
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
        for (const auto& component : kit.components) {
            if (!registry.findComponent(component.id.value).has_value()) {
                result.add("kit.component.missing",
                           "kit references an unregistered component",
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
        if (templ.resolution.width <= 0 || templ.resolution.height <= 0) {
            result.add("template.resolution.invalid",
                       "template resolution must be positive",
                       templ.id.value);
        }
        if (templ.pages.empty()) {
            result.add("template.pages.empty", "template must contain at least one page", templ.id.value);
        }
        for (const auto& kit : templ.requiredKits) {
            if (!registry.findKit(kit.id.value).has_value()) {
                result.add("template.kit.missing",
                           "template references an unregistered kit",
                           templ.id.value + ":" + kit.id.value);
            }
        }
        for (const auto& page : templ.pages) {
            if (page.id.empty() || page.title.empty() || page.templateType.empty()) {
                result.add("template.page.invalid",
                           "template page id, title and templateType must be set",
                           templ.id.value);
            }
        }
        return result;
    }
};

}  // namespace huayan::application::assets
