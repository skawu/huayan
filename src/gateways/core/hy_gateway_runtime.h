#pragma once

#include "hy_gateway_adapter.h"
#include "hy_gateway_registry.h"
#include "../bus/hy_gateway_bus_bridge.h"

#include <memory>

namespace huayan::Gateway {

class HyGatewayRuntime : public HyGatewayMessageSink {
public:
    explicit HyGatewayRuntime(huayan::Messaging::HyEmbeddedBus* bus = nullptr);

    void setBus(huayan::Messaging::HyEmbeddedBus* bus);
    void addAdapter(std::unique_ptr<HyGatewayAdapter> adapter);
    void start();
    void stop();

    void onProtocolMessage(const HyProtocolMessage& message) override;

private:
    HyGatewayRegistry m_registry;
    HyGatewayBusBridge m_busBridge;
};

} // namespace huayan::Gateway
