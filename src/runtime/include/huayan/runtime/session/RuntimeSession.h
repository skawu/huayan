#pragma once

#include <huayan/domain/project/Project.h>
#include <huayan/runtime/project/ProjectContext.h>
#include <huayan/runtime/tag/TagRegistry.h>

namespace huayan::runtime::session {

enum class RuntimeState {
    Created,
    Loaded,
    Running,
    Stopped,
    Failed,
};

class RuntimeSession final {
public:
    [[nodiscard]] RuntimeState state() const noexcept
    {
        return state_;
    }

    [[nodiscard]] project::ProjectContext& projectContext() noexcept
    {
        return m_projectContext;
    }

    [[nodiscard]] const project::ProjectContext& projectContext() const noexcept
    {
        return m_projectContext;
    }

    [[nodiscard]] tag::TagRegistry& tagRegistry() noexcept
    {
        return m_tagRegistry;
    }

    [[nodiscard]] const tag::TagRegistry& tagRegistry() const noexcept
    {
        return m_tagRegistry;
    }

    bool loadProject(const domain::project::ProjectDocument& project)
    {
        if (!m_projectContext.loadProject(project)) {
            state_ = RuntimeState::Failed;
            return false;
        }
        state_ = RuntimeState::Loaded;
        return true;
    }

    bool start()
    {
        if (state_ != RuntimeState::Loaded && state_ != RuntimeState::Stopped) {
            return false;
        }
        state_ = RuntimeState::Running;
        return true;
    }

    bool stop()
    {
        if (state_ != RuntimeState::Running) {
            return false;
        }
        state_ = RuntimeState::Stopped;
        return true;
    }

private:
    RuntimeState state_{RuntimeState::Created};
    project::ProjectContext m_projectContext;
    tag::TagRegistry m_tagRegistry;
};

}  // namespace huayan::runtime::session
