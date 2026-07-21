#pragma once

#include "huayan/core/HyValue.h"

#include <chrono>
#include <string>

namespace Huayan::Tags {

class HyTagValue {
public:
    std::string tagId;
    Huayan::Core::HyValue value;
    std::string quality;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace Huayan::Tags
