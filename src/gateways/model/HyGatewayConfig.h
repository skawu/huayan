#pragma once

#include "HyDeviceEndpoint.h"

#include <string>
#include <vector>

namespace Huayan::Gateway {

class HyGatewayConfig {
public:
    std::string gatewayId;
    std::vector<HyDeviceEndpoint> endpoints;
};

} // namespace Huayan::Gateway
