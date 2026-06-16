#include "HyProjectModelEngine.h"
#include "HyProjectDocument.h"
#include "HyRuntimeModelSnapshot.h"

namespace Huayan::Project {

class HyProjectModelEngine::Impl {
public:
    Impl() = default;
};

HyProjectModelEngine::HyProjectModelEngine()
    : d(std::make_unique<Impl>())
{
}

HyProjectModelEngine::~HyProjectModelEngine() = default;

std::shared_ptr<HyProjectDocument> HyProjectModelEngine::loadProject(const QString& path)
{
    Q_UNUSED(path)

    auto doc = std::make_shared<HyProjectDocument>();
    doc->projectId = QStringLiteral("hy-empty-project");
    doc->name = QStringLiteral("Empty Huayan Project");
    doc->schemaVersion = QStringLiteral("0.2");
    return doc;
}

bool HyProjectModelEngine::validateProject(const HyProjectDocument& doc)
{
    return !doc.projectId.isEmpty() && !doc.schemaVersion.isEmpty();
}

std::shared_ptr<HyRuntimeModelSnapshot> HyProjectModelEngine::buildRuntimeSnapshot(const HyProjectDocument& doc)
{
    auto snapshot = std::make_shared<HyRuntimeModelSnapshot>();
    snapshot->projectId = doc.projectId;
    snapshot->projectVersion = doc.schemaVersion;

    if (!doc.pages.isEmpty()) {
        snapshot->entryPageId = doc.pages.first().pageId;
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

} // namespace Huayan::Project
