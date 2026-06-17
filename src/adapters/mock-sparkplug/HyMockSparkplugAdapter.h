#pragma once

#include <string>

namespace Huayan::Messaging {
class HyEmbeddedBus;
}

namespace Huayan::Adapters {

class HyMockSparkplugAdapter {
public:
    explicit HyMockSparkplugAdapter(Huayan::Messaging::HyEmbeddedBus* bus);

    void publishSampleValue(const std::string& tagId, double value);

private:
    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
};

} // namespace Huayan::Adapters
