#pragma once

#include <huayan/Core/HyValue.h>

#include <map>
#include <string>
#include <vector>

namespace huayan::Project {

struct HyRuntimeComponentSnapshot {
    std::string componentId;
    std::string type;
    std::map<std::string, huayan::Core::HyValue> properties;
};

struct HyRuntimePageSnapshot {
    std::string pageId;
    std::string name;
    std::vector<HyRuntimeComponentSnapshot> components;
};

struct HyRuntimeBindingSnapshot {
    std::string bindingId;
    std::string sourceTagId;
    std::string targetPageId;
    std::string targetComponentId;
    std::string targetProperty;
};

class HyRuntimeModelSnapshot {
public:
    std::string projectId;
    std::string projectVersion;
    std::string entryPageId;

    std::vector<HyRuntimePageSnapshot> pages;
    std::vector<HyRuntimeBindingSnapshot> bindings;
};

} // namespace huayan::Project
