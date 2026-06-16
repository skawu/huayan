#include "HyMqttAdapter.h"

#include <chrono>

namespace Huayan::Gateway::Adapters {

std::string HyMqttAdapter::adapterName() const
{
    return "hy-adapter-mqtt";
}

void HyMqttAdapter::setMessageSink(Huayan::Gateway::HyGatewayMessageSink* sink)
{
    m_sink = sink;
}

void HyMqttAdapter::start()
{
    m_started = true;
}

void HyMqttAdapter::stop()
{
    m_started = false;
}

void HyMqttAdapter::ingestPointValue(const std::string& deviceId,
                                     const std::string& pointId,
                                     const Huayan::Core::HyValue& value)
{
    if (!m_started || !m_sink) {
        return;
    }

    Huayan::Gateway::HyProtocolMessage message;
    message.topic = "gateway/mqtt/telemetry";
    message.deviceId = deviceId;
    message.pointId = pointId;
    message.type = Huayan::Gateway::HyProtocolMessageType::Telemetry;
    message.value = value;
    message.quality = "Good";
    message.timestamp = std::chrono::system_clock::now();

    m_sink->onProtocolMessage(message);
}

} // namespace Huayan::Gateway::Adapters
