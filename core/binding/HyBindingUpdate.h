#pragma once

#include "../common/HyValue.h"

#include <string>

namespace Huayan::Binding {

class HyBindingUpdate {
public:
    std::string pageId;
    std::string componentId;
    std::string propertyName;
    Huayan::Core::HyValue value;
};

} // namespace Huayan::Binding
