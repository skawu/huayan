#include "hy_gateway_runtime.h"

namespace huayan::Gateway {

HyGatewayRuntime::HyGatewayRuntime(huayan::Messaging::HyEmbeddedBus* bus)
    : m_busBridge(bus)
{
}

void HyGatewayRuntime::setBus(huayan::Messaging::HyEmbeddedBus* bus)
{
    m_busBridge.setBus(bus);
}

void HyGatewayRuntime::addAdapter(std::unique_ptr<HyGatewayAdapter> adapter)
{
    if (!adapter) {
        return;
    }
    adapter->setMessageSink(this);
    m_registry.addAdapter(std::move(adapter));
}

void HyGatewayRuntime::start()
{
    for (auto* adapter : m_registry.adapters()) {
        adapter->start();
    }
}

void HyGatewayRuntime::stop()
{
    for (auto* adapter : m_registry.adapters()) {
        adapter->stop();
    }
}

void HyGatewayRuntime::onProtocolMessage(const HyProtocolMessage& message)
{
    m_busBridge.publishProtocolMessage(message);
}

} // namespace huayan::Gateway
