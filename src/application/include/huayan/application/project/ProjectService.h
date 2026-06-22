#pragma once

#include <huayan/domain/project/Project.h>

#include <optional>
#include <string_view>

namespace huayan::application::project {

class IProjectQueryService {
public:
    virtual ~IProjectQueryService() = default;

    [[nodiscard]] virtual std::optional<domain::project::ProjectDocument> currentProject() const = 0;
    [[nodiscard]] virtual bool hasTag(std::string_view tagId) const = 0;
};

class IProjectCommandService {
public:
    virtual ~IProjectCommandService() = default;

    virtual bool loadProject(const domain::project::ProjectDocument& project) = 0;
    virtual bool addTagReference(std::string_view tagId) = 0;
};

}  // namespace huayan::application::project
