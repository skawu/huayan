#pragma once

#include <string>

namespace huayan::Messaging {
class HyEmbeddedBus;
}

namespace huayan::Adapters {

class HyMockSparkplugAdapter {
public:
    explicit HyMockSparkplugAdapter(huayan::Messaging::HyEmbeddedBus* bus);

    void publishSampleValue(const std::string& tagId, double value);

private:
    huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
};

} // namespace huayan::Adapters
