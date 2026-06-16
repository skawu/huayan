#pragma once

#include <map>
#include <string>

namespace Huayan::Gateway {

class HyDeviceEndpoint {
public:
    std::string endpointId;
    std::string protocol;
    std::string address;
    std::map<std::string, std::string> options;
};

} // namespace Huayan::Gateway
