#pragma once

#include "HyTagValue.h"
#include "../messaging/bus/HyBusMessage.h"
#include "../messaging/bus/HyEmbeddedBus.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Huayan::Tags {

class HyTagValueListener {
public:
    virtual ~HyTagValueListener() = default;
    virtual void onTagValueChanged(
        const std::string& tagId,
        const Huayan::Core::HyValue& value,
        std::chrono::system_clock::time_point timestamp) = 0;
};

class HyTagService : public Huayan::Messaging::HyBusListener {
public:
    /// Register a tag with metadata. Returns false if tagId already exists.
    bool registerTag(const std::string& id, const std::string& type,
                     const std::string& unit, const std::string& description);

    /// Unregister a tag. Returns false if tagId does not exist.
    bool unregisterTag(const std::string& id);

    bool hasTag(const std::string& tagId) const;
    Huayan::Core::HyValue value(const std::string& tagId) const;
    HyTagValue tagValue(const std::string& tagId) const;

    /// Returns metadata for a registered tag.
    TagInfo tagInfo(const std::string& tagId) const;

    /// Returns list of all registered tag IDs.
    std::vector<std::string> listTags() const;

    /// Find tags matching a wildcard pattern (* and ? supported).
    std::vector<std::string> findTags(const std::string& pattern) const;

    /// Update a tag's value, notify listeners, publish to embedded bus.
    void updateTagValue(const std::string& tagId,
                        const Huayan::Core::HyValue& value,
                        std::chrono::system_clock::time_point timestamp);

    void addListener(HyTagValueListener* listener);

    /// Set the embedded bus for publishing tag value updates.
    void setBus(Huayan::Messaging::HyEmbeddedBus* bus);

    void onBusMessage(const Huayan::Messaging::HyBusMessage& message) override;

private:
    std::unordered_map<std::string, HyTagValue> m_values;
    std::unordered_map<std::string, TagInfo> m_storage;
    std::vector<HyTagValueListener*> m_listeners;
    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;

    /// Match a string against a wildcard pattern (* and ?).
    static bool wildcardMatch(const std::string& pattern, const std::string& str);

    /// Notify all registered listeners of a value change.
    void notifyListeners(const std::string& tagId,
                         const Huayan::Core::HyValue& value,
                         std::chrono::system_clock::time_point timestamp);

    /// Publish tag value update to the embedded bus.
    void publishToBus(const std::string& tagId,
                      const Huayan::Core::HyValue& value,
                      std::chrono::system_clock::time_point timestamp);
};

} // namespace Huayan::Tags
