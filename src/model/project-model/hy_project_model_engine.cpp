#include "hy_project_model_engine.h"
#include "hy_project_document.h"
#include "hy_runtime_model_snapshot.h"

namespace huayan::Project {

class HyProjectModelEngine::Impl {
public:
    Impl() = default;
};

HyProjectModelEngine::HyProjectModelEngine()
    : d(std::make_unique<Impl>())
{
}

HyProjectModelEngine::~HyProjectModelEngine() = default;

std::shared_ptr<HyProjectDocument> HyProjectModelEngine::loadProject(const std::string& path)
{
    (void)path;

    auto doc = std::make_shared<HyProjectDocument>();
    doc->projectId = "hy-empty-project";
    doc->name = "Empty Huayan Project";
    doc->schemaVersion = "0.2";
    return doc;
}

bool HyProjectModelEngine::validateProject(const HyProjectDocument& doc)
{
    return !doc.projectId.empty() && !doc.schemaVersion.empty();
}

std::shared_ptr<HyRuntimeModelSnapshot> HyProjectModelEngine::buildRuntimeSnapshot(const HyProjectDocument& doc)
{
    auto snapshot = std::make_shared<HyRuntimeModelSnapshot>();
    snapshot->projectId = doc.projectId;
    snapshot->projectVersion = doc.schemaVersion;

    if (!doc.pages.empty()) {
        snapshot->entryPageId = doc.pages.front().pageId;
    }

    for (const auto& pageRef : doc.pages) {
        HyRuntimePageSnapshot page;
        page.pageId = pageRef.pageId;
        page.name = pageRef.name;
        snapshot->pages.push_back(page);
    }

    for (const auto& bindingRef : doc.bindings) {
        HyRuntimeBindingSnapshot binding;
        binding.bindingId = bindingRef.bindingId;
        binding.sourceTagId = bindingRef.sourceTagId;
        binding.targetPageId = bindingRef.targetPageId;
        binding.targetComponentId = bindingRef.targetComponentId;
        binding.targetProperty = bindingRef.targetProperty;
        snapshot->bindings.push_back(binding);
    }

    return snapshot;
}

} // namespace huayan::Project
