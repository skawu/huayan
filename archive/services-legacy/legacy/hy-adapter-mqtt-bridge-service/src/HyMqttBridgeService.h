#pragma once

#include "HyMqttBridgeServiceConfig.h"
#include "../../../src/messaging/bus/HyEmbeddedBus.h"
#include "../../../src/gateways/core/HyGatewayRuntime.h"
#include "../../../src/gateways/adapters/mqtt/HyMqttAdapter.h"

#include <memory>
#include <string>

namespace Huayan::Services {

class HyMqttBridgeService {
public:
    explicit HyMqttBridgeService(HyMqttBridgeServiceConfig config = {});

    void start();
    void stop();
    bool isRunning() const;

    Huayan::Messaging::HyEmbeddedBus& bus();
    Huayan::Gateway::Adapters::HyMqttAdapter* adapter();

    const HyMqttBridgeServiceConfig& config() const;

private:
    HyMqttBridgeServiceConfig m_config;
    bool m_running = false;
    Huayan::Messaging::HyEmbeddedBus m_bus;
    Huayan::Gateway::HyGatewayRuntime m_gatewayRuntime;
    Huayan::Gateway::Adapters::HyMqttAdapter* m_mqttAdapter = nullptr;
};

} // namespace Huayan::Services
