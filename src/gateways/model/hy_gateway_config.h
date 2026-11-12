#pragma once

#include "hy_device_endpoint.h"

#include <string>
#include <vector>

namespace huayan::Gateway {

class HyGatewayConfig {
public:
    std::string gatewayId;
    std::vector<HyDeviceEndpoint> endpoints;
};

} // namespace huayan::Gateway
