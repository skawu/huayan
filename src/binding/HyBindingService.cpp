#include "HyBindingService.h"

#include <chrono>

namespace Huayan::Binding {

void HyBindingService::loadSnapshot(const Huayan::Project::HyRuntimeModelSnapshot& snapshot)
{
    m_bindings = snapshot.bindings;
}

void HyBindingService::addListener(HyBindingUpdateListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
    }
}

void HyBindingService::onTagValueChanged(const std::string& tagId, const Huayan::Core::HyValue& value,
                                          std::chrono::system_clock::time_point /*timestamp*/)
{
    for (const auto& binding : m_bindings) {
        if (binding.sourceTagId != tagId) {
            continue;
        }

        HyBindingUpdate update;
        update.pageId = binding.targetPageId;
        update.componentId = binding.targetComponentId;
        update.propertyName = binding.targetProperty;
        update.value = value;

        for (auto* listener : m_listeners) {
            if (listener) {
                listener->onBindingUpdated(update);
            }
        }
    }
}

} // namespace Huayan::Binding
