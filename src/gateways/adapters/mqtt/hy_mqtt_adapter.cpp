#include "hy_mqtt_adapter.h"

#include <chrono>

namespace huayan::Gateway::Adapters {

std::string HyMqttAdapter::adapterName() const
{
    return "hy-adapter-mqtt";
}

void HyMqttAdapter::setMessageSink(huayan::Gateway::HyGatewayMessageSink* sink)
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
                                     const huayan::Core::HyValue& value)
{
    if (!m_started || !m_sink) {
        return;
    }

    huayan::Gateway::HyProtocolMessage message;
    message.topic = "gateway/mqtt/telemetry";
    message.deviceId = deviceId;
    message.pointId = pointId;
    message.type = huayan::Gateway::HyProtocolMessageType::Telemetry;
    message.value = value;
    message.quality = "Good";
    message.timestamp = std::chrono::system_clock::now();

    m_sink->onProtocolMessage(message);
}

} // namespace huayan::Gateway::Adapters
