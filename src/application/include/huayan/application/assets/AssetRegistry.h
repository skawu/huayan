#pragma once

#include <huayan/domain/assets/Asset.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace huayan::application::assets {

class AssetRegistry {
public:
    using TemplateDefinition = domain::assets::TemplateDefinition;
    using KitDefinition = domain::assets::KitDefinition;
    using ComponentDefinition = domain::assets::ComponentDefinition;

    bool registerTemplate(TemplateDefinition definition)
    {
        if (definition.id.empty()) {
            return false;
        }
        const auto id = definition.id.value;
        templates_[id] = std::move(definition);
        return true;
    }

    bool registerKit(KitDefinition definition)
    {
        if (definition.id.empty()) {
            return false;
        }
        const auto id = definition.id.value;
        kits_[id] = std::move(definition);
        return true;
    }

    bool registerComponent(ComponentDefinition definition)
    {
        if (definition.id.empty() || definition.type.empty()) {
            return false;
        }
        const auto id = definition.id.value;
        const auto existing = components_.find(id);
        if (existing != components_.end() && existing->second.type != definition.type) {
            componentIdByType_.erase(existing->second.type);
        }
        const auto type = definition.type;
        components_[id] = std::move(definition);
        componentIdByType_[type] = id;
        return true;
    }

    [[nodiscard]] std::optional<TemplateDefinition> findTemplate(std::string_view id) const
    {
        const auto it = templates_.find(std::string{id});
        if (it == templates_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<KitDefinition> findKit(std::string_view id) const
    {
        const auto it = kits_.find(std::string{id});
        if (it == kits_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<ComponentDefinition> findComponent(std::string_view id) const
    {
        const auto it = components_.find(std::string{id});
        if (it == components_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<ComponentDefinition> findComponentByType(std::string_view type) const
    {
        const auto it = componentIdByType_.find(std::string{type});
        if (it == componentIdByType_.end()) {
            return std::nullopt;
        }
        return findComponent(it->second);
    }

    [[nodiscard]] std::vector<TemplateDefinition> templates() const
    {
        std::vector<TemplateDefinition> result;
        result.reserve(templates_.size());
        for (const auto& [_, definition] : templates_) {
            result.push_back(definition);
        }
        return result;
    }

    [[nodiscard]] std::vector<KitDefinition> kits() const
    {
        std::vector<KitDefinition> result;
        result.reserve(kits_.size());
        for (const auto& [_, definition] : kits_) {
            result.push_back(definition);
        }
        return result;
    }

    [[nodiscard]] std::vector<ComponentDefinition> components() const
    {
        std::vector<ComponentDefinition> result;
        result.reserve(components_.size());
        for (const auto& [_, definition] : components_) {
            result.push_back(definition);
        }
        return result;
    }

private:
    std::unordered_map<std::string, TemplateDefinition> templates_;
    std::unordered_map<std::string, KitDefinition> kits_;
    std::unordered_map<std::string, ComponentDefinition> components_;
    std::unordered_map<std::string, std::string> componentIdByType_;
};

}  // namespace huayan::application::assets
