#pragma once

#include <huayan/domain/tag/Tag.h>

#include <optional>
#include <span>
#include <string_view>

namespace huayan::application::tag {

class ITagQueryService {
public:
    virtual ~ITagQueryService() = default;

    [[nodiscard]] virtual std::optional<domain::tag::TagSnapshot> findById(
        std::string_view tagId) const = 0;
};

class ITagCommandService {
public:
    virtual ~ITagCommandService() = default;

    virtual bool defineTag(const domain::tag::TagDefinition& definition) = 0;
    virtual bool updateSnapshot(const domain::tag::TagSnapshot& snapshot) = 0;
};

class ITagSubscriptionSink {
public:
    virtual ~ITagSubscriptionSink() = default;

    virtual void onTagUpdated(const domain::tag::TagSnapshot& snapshot) = 0;
};

class ITagSubscriptionService {
public:
    virtual ~ITagSubscriptionService() = default;

    /// Register a sink to receive tag-update notifications.
    virtual void subscribe(ITagSubscriptionSink* sink) = 0;

    /// Remove a previously registered sink. Safe to call with an unknown sink.
    virtual void unsubscribe(ITagSubscriptionSink* sink) = 0;

    /// Push a batch of tag snapshots to all registered sinks.
    virtual void publish(std::span<const domain::tag::TagSnapshot> snapshots) = 0;
};

}  // namespace huayan::application::tag
