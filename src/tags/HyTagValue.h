#pragma once

#include <huayan/Core/HyValue.h>

#include <chrono>
#include <string>

namespace huayan::Tags {

class HyTagValue {
public:
    std::string tagId;
    huayan::Core::HyValue value;
    std::string quality;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace huayan::Tags
