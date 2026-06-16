#pragma once

#include <string>

namespace Huayan::Services {

class HyMqttBridgeServiceConfig {
public:
    std::string serviceId = "hy-adapter-mqtt-bridge-service";
    std::string gatewayId = "hy-mqtt-gateway";
    std::string brokerUrl = "mqtt://127.0.0.1:1883";
    std::string clientId = "hy-adapter-mqtt-bridge-service";
    std::string inputTopic = "huayan/input/#";
};

} // namespace Huayan::Services
