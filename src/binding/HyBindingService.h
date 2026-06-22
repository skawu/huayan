#pragma once

#include "HyBindingUpdate.h"
#include "../project-model/HyRuntimeModelSnapshot.h"
#include "../tags/HyTagService.h"

#include <vector>

namespace Huayan::Binding {

class HyBindingUpdateListener {
public:
    virtual ~HyBindingUpdateListener() = default;
    virtual void onBindingUpdated(const HyBindingUpdate& update) = 0;
};

class HyBindingService : public Huayan::Tags::HyTagValueListener {
public:
    void loadSnapshot(const Huayan::Project::HyRuntimeModelSnapshot& snapshot);
    void addListener(HyBindingUpdateListener* listener);

    void onTagValueChanged(const std::string& tagId, const Huayan::Core::HyValue& value,
                           std::chrono::system_clock::time_point timestamp) override;

private:
    std::vector<Huayan::Project::HyRuntimeBindingSnapshot> m_bindings;
    std::vector<HyBindingUpdateListener*> m_listeners;
};

} // namespace Huayan::Binding
