#pragma once

#include <string>
#include <vector>

namespace huayan::Project {

struct HyProjectPageRef {
    std::string pageId;
    std::string name;
};

struct HyProjectTagRef {
    std::string tagId;
    std::string name;
    std::string type;
};

struct HyProjectBindingRef {
    std::string bindingId;
    std::string sourceTagId;
    std::string targetPageId;
    std::string targetComponentId;
    std::string targetProperty;
};

class HyProjectDocument {
public:
    std::string projectId;
    std::string name;
    std::string schemaVersion;

    std::vector<HyProjectPageRef> pages;
    std::vector<HyProjectTagRef> tags;
    std::vector<HyProjectBindingRef> bindings;
};

} // namespace huayan::Project
