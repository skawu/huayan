#include "huayan/tagstore/InMemoryTagStore.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace huayan::tagstore {

std::optional<domain::tag::TagSnapshot> InMemoryTagStore::findById(
    std::string_view tagId) const
{
    auto it = m_store.find(std::string(tagId));
    if (it == m_store.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool InMemoryTagStore::defineTag(const domain::tag::TagDefinition& definition)
{
    if (definition.id.empty()) {
        return false;
    }
    domain::tag::TagSnapshot snapshot;
    snapshot.definition = definition;
    // Default freshly-defined tag: unknown sample quality, never observed.
    m_store[definition.id.value] = snapshot;
    return true;
}

bool InMemoryTagStore::updateSnapshot(const domain::tag::TagSnapshot& snapshot)
{
    if (snapshot.definition.id.empty()) {
        return false;
    }
    m_store[snapshot.definition.id.value] = snapshot;
    publish(std::span<const domain::tag::TagSnapshot>(&snapshot, 1));
    return true;
}

void InMemoryTagStore::subscribe(application::tag::ITagSubscriptionSink* sink)
{
    if (sink && std::find(m_sinks.begin(), m_sinks.end(), sink) == m_sinks.end()) {
        m_sinks.push_back(sink);
    }
}

void InMemoryTagStore::unsubscribe(application::tag::ITagSubscriptionSink* sink)
{
    auto it = std::find(m_sinks.begin(), m_sinks.end(), sink);
    if (it != m_sinks.end()) {
        m_sinks.erase(it);
    }
}

void InMemoryTagStore::publish(std::span<const domain::tag::TagSnapshot> snapshots)
{
    for (auto* sink : m_sinks) {
        for (const auto& snapshot : snapshots) {
            sink->onTagUpdated(snapshot);
        }
    }
}

std::vector<domain::tag::TagSnapshot> InMemoryTagStore::findAll() const
{
    std::vector<domain::tag::TagSnapshot> out;
    out.reserve(m_store.size());
    for (const auto& kv : m_store) {
        out.push_back(kv.second);
    }
    return out;
}

}  // namespace huayan::tagstore
