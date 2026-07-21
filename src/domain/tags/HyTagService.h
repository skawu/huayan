#pragma once

#include "HyTagValue.h"
#include "../../messaging/bus/HyBusMessage.h"
#include "../../messaging/bus/HyEmbeddedBus.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace Huayan::Tags {

class HyTagValueListener {
public:
    virtual ~HyTagValueListener() = default;
    virtual void onTagValueChanged(const std::string& tagId, const Huayan::Core::HyValue& value) = 0;
};

class HyTagService : public Huayan::Messaging::HyBusListener {
public:
    bool hasTag(const std::string& tagId) const;
    Huayan::Core::HyValue value(const std::string& tagId) const;
    HyTagValue tagValue(const std::string& tagId) const;

    void addListener(HyTagValueListener* listener);
    void onBusMessage(const Huayan::Messaging::HyBusMessage& message) override;

private:
    std::unordered_map<std::string, HyTagValue> m_values;
    std::vector<HyTagValueListener*> m_listeners;
};

} // namespace Huayan::Tags
