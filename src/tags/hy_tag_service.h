#pragma once

#include "hy_tag_value.h"
#include "../messaging/bus/hy_bus_message.h"
#include "../messaging/bus/hy_embedded_bus.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace huayan::Tags {

class HyTagValueListener {
public:
    virtual ~HyTagValueListener() = default;
    virtual void onTagValueChanged(const std::string& tagId, const huayan::Core::HyValue& value) = 0;
};

class HyTagService : public huayan::Messaging::HyBusListener {
public:
    bool hasTag(const std::string& tagId) const;
    huayan::Core::HyValue value(const std::string& tagId) const;
    HyTagValue tagValue(const std::string& tagId) const;

    void addListener(HyTagValueListener* listener);
    void onBusMessage(const huayan::Messaging::HyBusMessage& message) override;

private:
    std::unordered_map<std::string, HyTagValue> m_values;
    std::vector<HyTagValueListener*> m_listeners;
};

} // namespace huayan::Tags
