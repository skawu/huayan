#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/application/assets/AssetValidator.h>
#include <huayan/domain/assets/Asset.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace huayan::runtime::assets {

struct RuntimeComponentAssetPlan {
    std::string itemId;
    std::string componentType;
    std::string componentAssetId;
    std::string runtimeEntryUri;
    std::vector<huayan::domain::assets::PropertyDefinition> bindableProperties;
    std::vector<huayan::domain::assets::ActionDefinition> actions;
};

struct RuntimePageAssetPlan {
    std::string pageId;
    std::string title;
    std::string templateType;
    std::vector<RuntimeComponentAssetPlan> components;
};

struct RuntimeTemplateAssetPlan {
    std::string templateId;
    std::string name;
    huayan::domain::assets::CanvasSize resolution;
    std::vector<RuntimePageAssetPlan> pages;
};

struct RuntimeAssetResolveResult {
    std::optional<RuntimeTemplateAssetPlan> plan;
    huayan::application::assets::AssetValidationResult validation;

    [[nodiscard]] bool ok() const noexcept
    {
        return plan.has_value() && validation.ok();
    }
};

class RuntimeAssetResolver {
public:
    [[nodiscard]] RuntimeAssetResolveResult resolveTemplate(
        const huayan::domain::assets::TemplateDefinition& templ,
        const huayan::application::assets::AssetRegistry& registry) const
    {
        huayan::application::assets::AssetValidator validator;
        RuntimeAssetResolveResult result;
        result.validation = validator.validateTemplate(templ, registry);
        if (!result.validation.ok()) {
            return result;
        }

        RuntimeTemplateAssetPlan plan;
        plan.templateId = templ.id.value;
        plan.name = templ.name;
        plan.resolution = templ.resolution;

        for (const auto& page : templ.pages) {
            RuntimePageAssetPlan pagePlan;
            pagePlan.pageId = page.id;
            pagePlan.title = page.title;
            pagePlan.templateType = page.templateType;

            for (const auto& componentRef : page.starterItems) {
                const auto component = registry.findComponent(componentRef.id.value);
                if (!component.has_value()) {
                    result.validation.add("runtime.component.missing",
                                          "page references an unregistered starter component",
                                          page.id + ":" + componentRef.id.value);
                    continue;
                }

                auto componentValidation = validator.validateComponent(*component);
                if (!componentValidation.ok()) {
                    for (const auto& issue : componentValidation.issues) {
                        result.validation.add(issue.code, issue.message, issue.assetId);
                    }
                    continue;
                }

                pagePlan.components.push_back(RuntimeComponentAssetPlan{
                    .itemId = component->id.value,
                    .componentType = component->type,
                    .componentAssetId = component->id.value,
                    .runtimeEntryUri = component->runtimeEntryUri,
                    .bindableProperties = component->bindableProperties,
                    .actions = component->actions,
                });
            }

            plan.pages.push_back(std::move(pagePlan));
        }

        if (result.validation.ok()) {
            result.plan = std::move(plan);
        }
        return result;
    }
};

}  // namespace huayan::runtime::assets
