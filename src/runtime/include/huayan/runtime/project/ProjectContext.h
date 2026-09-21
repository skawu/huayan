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
        m_project = project;
        return true;
    }

    bool addTagReference(std::string_view tagId) override
    {
        if (!m_project || tagId.empty()) {
            return false;
        }
        if (domain::project::referencesTag(*m_project, tagId)) {
            return true;
        }
        m_project->tagIds.emplace_back(std::string{tagId});
        return true;
    }

    [[nodiscard]] std::optional<domain::project::ProjectDocument> currentProject() const override
    {
        return m_project;
    }

    [[nodiscard]] bool hasTag(std::string_view tagId) const override
    {
        return m_project && domain::project::referencesTag(*m_project, tagId);
    }

private:
    std::optional<domain::project::ProjectDocument> m_project;
};

}  // namespace huayan::runtime::project
