#pragma once

#include "../model/hy_protocol_message.h"
#include "../../messaging/bus/hy_embedded_bus.h"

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
