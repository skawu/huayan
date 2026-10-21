#pragma once

#include <huayan/application/tag/TagService.h>

#include <unordered_map>
#include <vector>

namespace huayan::tagstore {

/// Canonical in-process Tag store: the single concrete owner of tag domain
/// state, implementing the three standard C++20 application ports
/// (query / command / subscription). No Qt types leak into this header.
///
/// This is the "test-double / runtime store responsibility" slice of #1020 —
/// concrete state lives here, behind the interfaces in huayan::application::tag,
/// so Runtime/Designer callers depend only on the abstract ports.
class InMemoryTagStore : public application::tag::ITagQueryService,
                         public application::tag::ITagCommandService,
                         public application::tag::ITagSubscriptionService {
public:
    [[nodiscard]] std::optional<domain::tag::TagSnapshot> findById(
        std::string_view tagId) const override;

    /// Enumerate all stored snapshots (concrete-store convenience; not part of
    /// the abstract ITagQueryService port).
    [[nodiscard]] std::vector<domain::tag::TagSnapshot> findAll() const;

    bool defineTag(const domain::tag::TagDefinition& definition) override;

    bool updateSnapshot(const domain::tag::TagSnapshot& snapshot) override;

    void subscribe(application::tag::ITagSubscriptionSink* sink) override;
    void unsubscribe(application::tag::ITagSubscriptionSink* sink) override;
    void publish(std::span<const domain::tag::TagSnapshot> snapshots) override;

private:
    std::unordered_map<std::string, domain::tag::TagSnapshot> m_store;
    std::vector<application::tag::ITagSubscriptionSink*> m_sinks;
};

}  // namespace huayan::tagstore
