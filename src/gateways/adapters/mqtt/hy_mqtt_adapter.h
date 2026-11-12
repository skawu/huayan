#pragma once

#include "../../core/hy_gateway_adapter.h"
#include "../../../platform/common/hy_value.h"

#include <string>

namespace huayan::Gateway::Adapters {

class HyMqttAdapter : public huayan::Gateway::HyGatewayAdapter {
public:
    std::string adapterName() const override;
    void setMessageSink(huayan::Gateway::HyGatewayMessageSink* sink) override;
    void start() override;
    void stop() override;

    void ingestPointValue(const std::string& deviceId,
                          const std::string& pointId,
                          const huayan::Core::HyValue& value);

private:
    huayan::Gateway::HyGatewayMessageSink* m_sink = nullptr;
    bool m_started = false;
};

} // namespace huayan::Gateway::Adapters
