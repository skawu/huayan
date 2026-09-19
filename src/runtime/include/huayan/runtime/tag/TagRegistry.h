#pragma once

#include <huayan/application/tag/TagService.h>
#include <huayan/domain/tag/Tag.h>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace huayan::runtime::tag {

class TagRegistry final : public application::tag::ITagQueryService,
                          public application::tag::ITagCommandService {
public:
    bool defineTag(const domain::tag::TagDefinition& definition) override
    {
        if (definition.id.empty()) {
            return false;
        }

        auto snapshot = domain::tag::TagSnapshot{};
        snapshot.definition = definition;
        snapshot.quality = domain::tag::TagQuality::Unknown;
        m_tags[definition.id.value] = std::move(snapshot);
        return true;
    }

    bool updateSnapshot(const domain::tag::TagSnapshot& snapshot) override
    {
        if (snapshot.definition.id.empty()) {
            return false;
        }
        if (!domain::tag::isValueCompatible(snapshot.definition.dataType, snapshot.value)) {
            return false;
        }

        m_tags[snapshot.definition.id.value] = snapshot;
        return true;
    }

    [[nodiscard]] std::optional<domain::tag::TagSnapshot> findById(
        std::string_view tagId) const override
    {
        const auto it = m_tags.find(std::string{tagId});
        if (it == m_tags.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return m_tags.size();
    }

private:
    std::unordered_map<std::string, domain::tag::TagSnapshot> m_tags;
};

}  // namespace huayan::runtime::tag
