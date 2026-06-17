#pragma once

#include "../../platform/common/HyValue.h"

#include <chrono>
#include <string>

namespace Huayan::Gateway {

enum class HyProtocolMessageType {
    Telemetry,
    Command,
    Event
};

class HyProtocolMessage {
public:
    std::string topic;
    std::string deviceId;
    std::string pointId;
    HyProtocolMessageType type = HyProtocolMessageType::Telemetry;
    Huayan::Core::HyValue value;
    std::string quality = "Good";
    std::chrono::system_clock::time_point timestamp = std::chrono::system_clock::now();
};

} // namespace Huayan::Gateway
