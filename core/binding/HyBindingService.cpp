#include "HyBindingService.h"

namespace Huayan::Binding {

HyBindingService::HyBindingService(QObject* parent)
    : QObject(parent)
{
}

void HyBindingService::loadSnapshot(const Huayan::Project::HyRuntimeModelSnapshot& snapshot)
{
    m_bindings = snapshot.bindings;
}

void HyBindingService::onTagValueChanged(const QString& tagId, const QVariant& value)
{
    for (const auto& binding : std::as_const(m_bindings)) {
        if (binding.sourceTagId != tagId) {
            continue;
        }

        HyBindingUpdate update;
        update.pageId = binding.targetPageId;
        update.componentId = binding.targetComponentId;
        update.propertyName = binding.targetProperty;
        update.value = value;
        emit bindingUpdated(update);
    }
}

} // namespace Huayan::Binding
