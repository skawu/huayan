#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace huayan::domain::project {

struct ProjectId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct ProjectDocument {
    ProjectId id;
    std::string name;
    std::string description;
    std::string version{"1.0.0"};
    std::vector<std::string> tagIds;
};

[[nodiscard]] inline bool isValidProject(const ProjectDocument& project)
{
    return !project.id.empty() && !project.name.empty() && !project.version.empty();
}

[[nodiscard]] inline bool referencesTag(const ProjectDocument& project, std::string_view tagId)
{
    for (const auto& id : project.tagIds) {
        if (id == tagId) {
            return true;
        }
    }
    return false;
}

}  // namespace huayan::domain::project
