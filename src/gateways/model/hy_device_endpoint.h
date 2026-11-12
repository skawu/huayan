#pragma once

#include <map>
#include <string>

namespace huayan::Gateway {

class HyDeviceEndpoint {
public:
    std::string endpointId;
    std::string protocol;
    std::string address;
    std::map<std::string, std::string> options;
};

} // namespace huayan::Gateway
