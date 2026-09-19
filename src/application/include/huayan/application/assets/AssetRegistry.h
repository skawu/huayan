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
        m_templates[id] = std::move(definition);
        return true;
    }

    bool registerKit(KitDefinition definition)
    {
        if (definition.id.empty()) {
            return false;
        }
        const auto id = definition.id.value;
        m_kits[id] = std::move(definition);
        return true;
    }

    bool registerComponent(ComponentDefinition definition)
    {
        if (definition.id.empty() || definition.type.empty()) {
            return false;
        }
        const auto id = definition.id.value;
        const auto existing = m_components.find(id);
        if (existing != m_components.end() && existing->second.type != definition.type) {
            m_componentIdByType.erase(existing->second.type);
        }
        const auto type = definition.type;
        m_components[id] = std::move(definition);
        m_componentIdByType[type] = id;
        return true;
    }

    [[nodiscard]] std::optional<TemplateDefinition> findTemplate(std::string_view id) const
    {
        const auto it = m_templates.find(std::string{id});
        if (it == m_templates.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<KitDefinition> findKit(std::string_view id) const
    {
        const auto it = m_kits.find(std::string{id});
        if (it == m_kits.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<ComponentDefinition> findComponent(std::string_view id) const
    {
        const auto it = m_components.find(std::string{id});
        if (it == m_components.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::optional<ComponentDefinition> findComponentByType(std::string_view type) const
    {
        const auto it = m_componentIdByType.find(std::string{type});
        if (it == m_componentIdByType.end()) {
            return std::nullopt;
        }
        return findComponent(it->second);
    }

    [[nodiscard]] std::vector<TemplateDefinition> templates() const
    {
        std::vector<TemplateDefinition> result;
        result.reserve(m_templates.size());
        for (const auto& [_, definition] : m_templates) {
            result.push_back(definition);
        }
        return result;
    }

    [[nodiscard]] std::vector<KitDefinition> kits() const
    {
        std::vector<KitDefinition> result;
        result.reserve(m_kits.size());
        for (const auto& [_, definition] : m_kits) {
            result.push_back(definition);
        }
        return result;
    }

    [[nodiscard]] std::vector<ComponentDefinition> components() const
    {
        std::vector<ComponentDefinition> result;
        result.reserve(m_components.size());
        for (const auto& [_, definition] : m_components) {
            result.push_back(definition);
        }
        return result;
    }

private:
    std::unordered_map<std::string, TemplateDefinition> m_templates;
    std::unordered_map<std::string, KitDefinition> m_kits;
    std::unordered_map<std::string, ComponentDefinition> m_components;
    std::unordered_map<std::string, std::string> m_componentIdByType;
};

}  // namespace huayan::application::assets
