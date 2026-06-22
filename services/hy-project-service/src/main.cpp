#include <huayan/domain/project/Project.h>
#include <huayan/runtime/project/ProjectContext.h>

#include <iostream>

int main()
{
    huayan::runtime::project::ProjectContext context;

    auto project = huayan::domain::project::ProjectDocument{};
    project.id.value = "project.demo";
    project.name = "Demo project";
    project.version = "1.0.0";

    context.loadProject(project);
    context.addTagReference("tag.demo.runtime");

    std::cout << "hy_project_service project="
              << (context.currentProject() ? context.currentProject()->name : "none")
              << " hasTag=" << context.hasTag("tag.demo.runtime") << '\n';
    return 0;
}
