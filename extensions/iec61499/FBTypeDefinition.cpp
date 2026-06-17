#include "FBTypeDefinition.h"

bool FBTypeDefinition::isValid() const
{
    return !typeName.isEmpty();
}

bool FBTypeDefinition::operator==(const FBTypeDefinition &other) const
{
    return typeName == other.typeName
        && category == other.category
        && eventInputs == other.eventInputs
        && eventOutputs == other.eventOutputs
        && dataInputs == other.dataInputs
        && dataOutputs == other.dataOutputs;
}
