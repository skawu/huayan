#pragma once

#include "../common/hy_value.h"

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
