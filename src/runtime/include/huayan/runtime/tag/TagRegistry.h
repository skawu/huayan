#pragma once

#include <huayan/application/tag/TagService.h>
#include <huayan/domain/tag/Tag.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace huayan::runtime::tag {

class TagRegistry final : public application::tag::ITagQueryService,
                          public application::tag::ITagCommandService,
                          public application::tag::ITagSubscriptionService {
public:
    bool defineTag(const domain::tag::TagDefinition& definition) override
    {
        if (definition.id.empty()) {
            return false;
        }

        auto snapshot = domain::tag::TagSnapshot{};
        snapshot.definition = definition;
        snapshot.sampleQuality = domain::tag::SampleQuality::Unknown;
        snapshot.freshness = domain::tag::TagFreshness::NeverObserved;
        snapshot.connectivity = domain::tag::TagConnectivity::Unknown;
        m_tags[definition.id.value] = snapshot;
        publish(std::span<const domain::tag::TagSnapshot>{&m_tags[definition.id.value], 1});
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
        publish(std::span<const domain::tag::TagSnapshot>{&snapshot, 1});
        return true;
    }

    void subscribe(application::tag::ITagSubscriptionSink* sink) override
    {
        if (sink && std::find(m_sinks.begin(), m_sinks.end(), sink) == m_sinks.end()) {
            m_sinks.push_back(sink);
        }
    }

    void unsubscribe(application::tag::ITagSubscriptionSink* sink) override
    {
        auto it = std::find(m_sinks.begin(), m_sinks.end(), sink);
        if (it != m_sinks.end()) {
            m_sinks.erase(it);
        }
    }

    void publish(std::span<const domain::tag::TagSnapshot> snapshots) override
    {
        for (const auto& snap : snapshots) {
            for (auto* sink : m_sinks) {
                if (sink) {
                    sink->onTagUpdated(snap);
                }
            }
        }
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

    /// Enumerate every registered tag snapshot (used by legacy getAllTags()).
    [[nodiscard]] std::vector<domain::tag::TagSnapshot> findAll() const
    {
        std::vector<domain::tag::TagSnapshot> out;
        out.reserve(m_tags.size());
        for (const auto& kv : m_tags) {
            out.push_back(kv.second);
        }
        return out;
    }

private:
    std::unordered_map<std::string, domain::tag::TagSnapshot> m_tags;
    std::vector<application::tag::ITagSubscriptionSink*> m_sinks;
};

}  // namespace huayan::runtime::tag
