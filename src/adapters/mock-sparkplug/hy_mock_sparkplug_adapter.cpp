#include "hy_mock_sparkplug_adapter.h"
#include "../../messaging/bus/hy_embedded_bus.h"

#include <chrono>

namespace huayan::Adapters {

HyMockSparkplugAdapter::HyMockSparkplugAdapter(huayan::Messaging::HyEmbeddedBus* bus)
    : m_bus(bus)
{
}

void HyMockSparkplugAdapter::publishSampleValue(const std::string& tagId, double value)
{
    if (!m_bus) {
        return;
    }

    huayan::Messaging::HyBusMessage message;
    message.topic = "spBv1.0/huayan/DDATA/mock-node/mock-device";
    message.schema = "sparkplug.metric.sample.v1";
    message.timestamp = std::chrono::system_clock::now();
    message.payload.emplace("tagId", tagId);
    message.payload.emplace("value", value);
    message.payload.emplace("quality", std::string("Good"));

    m_bus->publish(message);
}

} // namespace huayan::Adapters
