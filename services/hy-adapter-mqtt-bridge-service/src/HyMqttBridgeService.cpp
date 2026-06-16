#include "HyMqttBridgeService.h"

namespace Huayan::Services {

HyMqttBridgeService::HyMqttBridgeService(HyMqttBridgeServiceConfig config)
    : m_config(std::move(config))
    , m_gatewayRuntime(&m_bus)
{
    auto adapter = std::make_unique<Huayan::Gateway::Adapters::HyMqttAdapter>();
    m_mqttAdapter = adapter.get();
    m_gatewayRuntime.addAdapter(std::move(adapter));
}

void HyMqttBridgeService::start()
{
    if (m_running) {
        return;
    }
    m_gatewayRuntime.start();
    m_running = true;
}

void HyMqttBridgeService::stop()
{
    if (!m_running) {
        return;
    }
    m_gatewayRuntime.stop();
    m_running = false;
}

bool HyMqttBridgeService::isRunning() const
{
    return m_running;
}

Huayan::Messaging::HyEmbeddedBus& HyMqttBridgeService::bus()
{
    return m_bus;
}

Huayan::Gateway::Adapters::HyMqttAdapter* HyMqttBridgeService::adapter()
{
    return m_mqttAdapter;
}

const HyMqttBridgeServiceConfig& HyMqttBridgeService::config() const
{
    return m_config;
}

} // namespace Huayan::Services
