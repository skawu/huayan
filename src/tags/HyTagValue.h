#pragma once

#include "../common/HyValue.h"

#include <chrono>
#include <string>

namespace Huayan::Tags {

/// Metadata describing a registered tag.
struct TagInfo {
    std::string id;
    std::string type;           ///< "Double", "Int", "Bool", "String"
    std::string unit;
    std::string description;
    Huayan::Core::HyValue lastValue;
    std::chrono::system_clock::time_point lastTimestamp;
};

class HyTagValue {
public:
    std::string tagId;
    Huayan::Core::HyValue value;
    std::string quality;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace Huayan::Tags
