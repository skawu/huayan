#include "hy_gateway_bus_bridge.h"

namespace huayan::Gateway {

HyGatewayBusBridge::HyGatewayBusBridge(huayan::Messaging::HyEmbeddedBus* bus)
    : m_bus(bus)
{
}

void HyGatewayBusBridge::setBus(huayan::Messaging::HyEmbeddedBus* bus)
{
    m_bus = bus;
}

void HyGatewayBusBridge::publishProtocolMessage(const HyProtocolMessage& protocolMessage) const
{
    if (!m_bus) {
        return;
    }

    huayan::Messaging::HyBusMessage busMessage;
    busMessage.topic = protocolMessage.topic;
    busMessage.schema = "gateway.protocol.message.v1";
    busMessage.timestamp = protocolMessage.timestamp;
    busMessage.payload.emplace("deviceId", protocolMessage.deviceId);
    busMessage.payload.emplace("tagId", protocolMessage.pointId);
    busMessage.payload.emplace("value", protocolMessage.value);
    busMessage.payload.emplace("quality", protocolMessage.quality);

    m_bus->publish(busMessage);
}

} // namespace huayan::Gateway
