#pragma once

#include "../model/HyProtocolMessage.h"
#include "../../core/messaging/bus/HyEmbeddedBus.h"

namespace Huayan::Gateway {

class HyGatewayBusBridge {
public:
    explicit HyGatewayBusBridge(Huayan::Messaging::HyEmbeddedBus* bus = nullptr);

    void setBus(Huayan::Messaging::HyEmbeddedBus* bus);
    void publishProtocolMessage(const HyProtocolMessage& protocolMessage) const;

private:
    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
};

} // namespace Huayan::Gateway
