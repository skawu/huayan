#pragma once

#include "HyGatewayAdapter.h"
#include "HyGatewayRegistry.h"
#include "../bus/HyGatewayBusBridge.h"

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
