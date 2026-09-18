#pragma once

#include "HyBindingUpdate.h"
#include "../project-model/HyRuntimeModelSnapshot.h"
#include "../tags/HyTagService.h"

#include <vector>

namespace huayan::Binding {

class HyBindingUpdateListener {
public:
    virtual ~HyBindingUpdateListener() = default;
    virtual void onBindingUpdated(const HyBindingUpdate& update) = 0;
};

class HyBindingService : public huayan::Tags::HyTagValueListener {
public:
    void loadSnapshot(const huayan::Project::HyRuntimeModelSnapshot& snapshot);
    void addListener(HyBindingUpdateListener* listener);

    void onTagValueChanged(const std::string& tagId, const huayan::Core::HyValue& value) override;

private:
    std::vector<huayan::Project::HyRuntimeBindingSnapshot> m_bindings;
    std::vector<HyBindingUpdateListener*> m_listeners;
};

} // namespace huayan::Binding
