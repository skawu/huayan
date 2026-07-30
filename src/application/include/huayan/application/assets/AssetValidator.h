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

        for (const auto& component : kit.components) {
            const auto registered = registry.findComponent(component.id.value);
            if (!registered.has_value()) {
                result.add("kit.component.missing",
                           "kit references an unregistered component",
                           kit.id.value + ":" + component.id.value);
                continue;
            }
            if (!component.version.empty() && registered->version.value != component.version.value) {
                result.add("kit.component.versionMismatch",
                           "kit component reference version does not match the registered component",
                           kit.id.value + ":" + component.id.value);
            }
        }

        std::unordered_set<std::string> stateMachineIds;
        for (const auto& stateMachine : kit.stateMachines) {
            if (stateMachine.id.empty()) {
                result.add("kit.stateMachine.id.empty",
                           "state machine id must not be empty",
                           kit.id.value);
                continue;
            }
            if (!stateMachineIds.insert(stateMachine.id).second) {
                result.add("kit.stateMachine.id.duplicate",
                           "state machine id must be unique within a kit",
                           kit.id.value + ":" + stateMachine.id);
            }
            if (stateMachine.states.empty()) {
                result.add("kit.stateMachine.states.empty",
                           "state machine must contain at least one state",
                           kit.id.value + ":" + stateMachine.id);
            }
            std::unordered_set<std::string> states;
            for (const auto& state : stateMachine.states) {
                if (state.empty()) {
                    result.add("kit.stateMachine.state.empty",
                               "state name must not be empty",
                               kit.id.value + ":" + stateMachine.id);
                } else if (!states.insert(state).second) {
                    result.add("kit.stateMachine.state.duplicate",
                               "state names must be unique within a state machine",
                               kit.id.value + ":" + stateMachine.id + ":" + state);
                }
            }
        }

        std::unordered_set<std::string> methodIds;
        for (const auto& method : kit.methods) {
            if (method.id.empty() || method.name.empty()) {
                result.add("kit.method.invalid",
                           "kit method id and name must not be empty",
                           kit.id.value);
                continue;
            }
            if (!methodIds.insert(method.id).second) {
                result.add("kit.method.id.duplicate",
                           "kit method id must be unique",
                           kit.id.value + ":" + method.id);
            }
        }

        std::unordered_set<std::string> objectTypeIds;
        for (const auto& objectType : kit.objectTypes) {
            if (objectType.id.empty() || objectType.name.empty()) {
                result.add("kit.objectType.invalid",
                           "object type id and name must not be empty",
                           kit.id.value);
                continue;
            }
            if (!objectTypeIds.insert(objectType.id).second) {
                result.add("kit.objectType.id.duplicate",
                           "object type id must be unique within a kit",
                           kit.id.value + ":" + objectType.id);
            }
            if (!objectType.stateMachineRef.empty()
                && !stateMachineIds.contains(objectType.stateMachineRef)) {
                result.add("kit.objectType.stateMachine.missing",
                           "object type references an unknown state machine",
                           kit.id.value + ":" + objectType.id + ":" + objectType.stateMachineRef);
            }

            std::unordered_set<std::string> variableIds;
            for (const auto& variable : objectType.variables) {
                if (variable.id.empty() || variable.dataType.empty()) {
                    result.add("kit.objectType.variable.invalid",
                               "object type variable id and dataType must not be empty",
                               kit.id.value + ":" + objectType.id);
                    continue;
                }
                if (!variableIds.insert(variable.id).second) {
                    result.add("kit.objectType.variable.id.duplicate",
                               "object type variable id must be unique",
                               kit.id.value + ":" + objectType.id + ":" + variable.id);
                }
            }

            std::unordered_set<std::string> objectMethodIds;
            for (const auto& method : objectType.methods) {
                if (method.id.empty() || method.name.empty()) {
                    result.add("kit.objectType.method.invalid",
                               "object type method id and name must not be empty",
                               kit.id.value + ":" + objectType.id);
                    continue;
                }
                if (!objectMethodIds.insert(method.id).second) {
                    result.add("kit.objectType.method.id.duplicate",
                               "object type method id must be unique",
                               kit.id.value + ":" + objectType.id + ":" + method.id);
                }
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
        for (const auto& kit : templ.requiredKits) {
            const auto registered = registry.findKit(kit.id.value);
            if (!registered.has_value()) {
                result.add("template.kit.missing",
                           "template references an unregistered kit",
                           templ.id.value + ":" + kit.id.value);
                continue;
            }
            if (!kit.version.empty() && registered->version.value != kit.version.value) {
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
            for (const auto& item : page.starterItems) {
                const auto registered = registry.findComponent(item.id.value);
                if (!registered.has_value()) {
                    result.add("template.page.component.missing",
                               "template page references an unregistered component",
                               templ.id.value + ":" + page.id + ":" + item.id.value);
                    continue;
                }
                if (!item.version.empty() && registered->version.value != item.version.value) {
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
