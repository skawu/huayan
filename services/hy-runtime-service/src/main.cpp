#include <huayan/domain/project/Project.h>
#include <huayan/domain/tag/Tag.h>
#include <huayan/runtime/Module.h>
#include <huayan/runtime/session/RuntimeSession.h>

#include <iostream>

int main()
{
    huayan::runtime::session::RuntimeSession session;

    auto project = huayan::domain::project::ProjectDocument{};
    project.id.value = "project.demo";
    project.name = "Demo project";
    project.version = "1.0.0";

    auto definition = huayan::domain::tag::TagDefinition{};
    definition.id.value = "tag.demo.runtime";
    definition.name = "Runtime demo tag";
    definition.dataType = huayan::domain::tag::TagDataType::Double;

    session.loadProject(project);
    session.projectContext().addTagReference(definition.id.value);
    session.tagRegistry().defineTag(definition);
    session.start();

    std::cout << huayan::runtime::moduleName << " tags=" << session.tagRegistry().size()
              << " hasTag=" << session.projectContext().hasTag(definition.id.value)
              << '\n';
    return 0;
}
