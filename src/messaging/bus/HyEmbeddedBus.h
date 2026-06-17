#pragma once

#include "HyBusMessage.h"

#include <vector>

namespace Huayan::Messaging {

class HyBusListener {
public:
    virtual ~HyBusListener() = default;
    virtual void onBusMessage(const HyBusMessage& message) = 0;
};

class HyEmbeddedBus {
public:
    void addListener(HyBusListener* listener);
    void publish(const HyBusMessage& message) const;

private:
    std::vector<HyBusListener*> m_listeners;
};

} // namespace Huayan::Messaging
