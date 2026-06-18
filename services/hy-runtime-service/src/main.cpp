#include <huayan/domain/tag/Tag.h>
#include <huayan/runtime/Module.h>
#include <huayan/runtime/tag/TagRegistry.h>

#include <iostream>

int main()
{
    huayan::runtime::tag::TagRegistry registry;

    auto definition = huayan::domain::tag::TagDefinition{};
    definition.id.value = "tag.demo.runtime";
    definition.name = "Runtime demo tag";
    definition.dataType = huayan::domain::tag::TagDataType::Double;

    registry.defineTag(definition);

    std::cout << huayan::runtime::moduleName << " tags=" << registry.size() << '\n';
    return 0;
}
