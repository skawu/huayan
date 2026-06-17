#pragma once

#include "../../core/HyGatewayAdapter.h"
#include "../../../platform/common/HyValue.h"

#include <string>

namespace Huayan::Gateway::Adapters {

class HyMqttAdapter : public Huayan::Gateway::HyGatewayAdapter {
public:
    std::string adapterName() const override;
    void setMessageSink(Huayan::Gateway::HyGatewayMessageSink* sink) override;
    void start() override;
    void stop() override;

    void ingestPointValue(const std::string& deviceId,
                          const std::string& pointId,
                          const Huayan::Core::HyValue& value);

private:
    Huayan::Gateway::HyGatewayMessageSink* m_sink = nullptr;
    bool m_started = false;
};

} // namespace Huayan::Gateway::Adapters
