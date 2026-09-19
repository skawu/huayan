#pragma once

#include "../model/HyProtocolMessage.h"
#include "../../messaging/bus/HyEmbeddedBus.h"

namespace huayan::Gateway {

class HyGatewayBusBridge {
public:
    explicit HyGatewayBusBridge(huayan::Messaging::HyEmbeddedBus* bus = nullptr);

    void setBus(huayan::Messaging::HyEmbeddedBus* bus);
    void publishProtocolMessage(const HyProtocolMessage& protocolMessage) const;

private:
    huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
};

} // namespace huayan::Gateway
