#include "hy_gateway_registry.h"

namespace huayan::Gateway {

void HyGatewayRegistry::addAdapter(std::unique_ptr<HyGatewayAdapter> adapter)
{
    if (adapter) {
        m_adapters.push_back(std::move(adapter));
    }
}

std::vector<HyGatewayAdapter*> HyGatewayRegistry::adapters() const
{
    std::vector<HyGatewayAdapter*> result;
    result.reserve(m_adapters.size());
    for (const auto& adapter : m_adapters) {
        result.push_back(adapter.get());
    }
    return result;
}

} // namespace huayan::Gateway
