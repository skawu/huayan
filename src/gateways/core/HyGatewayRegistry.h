#pragma once

#include "HyGatewayAdapter.h"

#include <memory>
#include <vector>

namespace Huayan::Gateway {

class HyGatewayRegistry {
public:
    void addAdapter(std::unique_ptr<HyGatewayAdapter> adapter);

    std::vector<HyGatewayAdapter*> adapters() const;

private:
    std::vector<std::unique_ptr<HyGatewayAdapter>> m_adapters;
};

} // namespace Huayan::Gateway
