#pragma once

#include "../common/HyValue.h"

#include <string>

namespace huayan::Binding {

class HyBindingUpdate {
public:
    std::string pageId;
    std::string componentId;
    std::string propertyName;
    huayan::Core::HyValue value;
};

} // namespace huayan::Binding
