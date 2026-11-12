#pragma once

#include "hy_gateway_adapter.h"

#include <memory>
#include <vector>

namespace huayan::Gateway {

class HyGatewayRegistry {
public:
    void addAdapter(std::unique_ptr<HyGatewayAdapter> adapter);

    std::vector<HyGatewayAdapter*> adapters() const;

private:
    std::vector<std::unique_ptr<HyGatewayAdapter>> m_adapters;
};

} // namespace huayan::Gateway
