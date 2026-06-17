#pragma once

#include "../../platform/common/HyValue.h"

#include <chrono>
#include <map>
#include <string>

namespace Huayan::Messaging {

class HyBusMessage {
public:
    std::string topic;
    std::string schema;
    std::map<std::string, Huayan::Core::HyValue> payload;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace Huayan::Messaging
