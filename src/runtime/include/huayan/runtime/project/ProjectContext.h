#pragma once

#include <huayan/application/project/ProjectService.h>
#include <huayan/domain/project/Project.h>

#include <optional>
#include <string>
#include <string_view>

namespace huayan::runtime::project {

class ProjectContext final : public application::project::IProjectQueryService,
                             public application::project::IProjectCommandService {
public:
    bool loadProject(const domain::project::ProjectDocument& project) override
    {
        if (!domain::project::isValidProject(project)) {
            return false;
        }
        project_ = project;
        return true;
    }

    bool addTagReference(std::string_view tagId) override
    {
        if (!project_ || tagId.empty()) {
            return false;
        }
        if (domain::project::referencesTag(*project_, tagId)) {
            return true;
        }
        project_->tagIds.emplace_back(std::string{tagId});
        return true;
    }

    [[nodiscard]] std::optional<domain::project::ProjectDocument> currentProject() const override
    {
        return project_;
    }

    [[nodiscard]] bool hasTag(std::string_view tagId) const override
    {
        return project_ && domain::project::referencesTag(*project_, tagId);
    }

private:
    std::optional<domain::project::ProjectDocument> project_;
};

}  // namespace huayan::runtime::project
