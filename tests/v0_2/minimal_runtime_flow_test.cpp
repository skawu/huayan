#include "../../src/model/project-model/hy_project_model_engine.h"
#include "../../src/model/project-model/hy_project_document.h"
#include "../../src/model/project-model/hy_runtime_model_snapshot.h"
#include "../../src/messaging/bus/hy_embedded_bus.h"
#include "../../src/adapters/mock-sparkplug/hy_mock_sparkplug_adapter.h"
#include "../../src/tags/hy_tag_service.h"
#include "../../src/binding/hy_binding_service.h"
#include "../../src/binding/hy_binding_update.h"
#include "../../src/platform/common/hy_value.h"

#include <cmath>
#include <vector>

class CaptureBindingUpdates : public huayan::Binding::HyBindingUpdateListener {
public:
    void onBindingUpdated(const huayan::Binding::HyBindingUpdate& update) override
    {
        updates.push_back(update);
    }

    std::vector<huayan::Binding::HyBindingUpdate> updates;
};

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *what)
{
    if (condition) {
        std::printf("  [PASS] %s\n", what);
    } else {
        std::printf("  [FAIL] %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main()
{
    huayan::Project::HyProjectDocument doc;
    doc.projectId = "demo-project";
    doc.name = "Demo Project";
    doc.schemaVersion = "0.2";
    doc.pages.push_back({"main", "Main"});
    doc.tags.push_back({"demo.motor.current", "Motor Current", "double"});
    doc.bindings.push_back({
        "binding-1",
        "demo.motor.current",
        "main",
        "motorCurrentText",
        "text"
    });

    huayan::Project::HyProjectModelEngine engine;
    check(engine.validateProject(doc), "engine.validateProject(doc)");
    auto snapshot = engine.buildRuntimeSnapshot(doc);
    check(snapshot != nullptr, "runtime snapshot is built from the project document");
    check(snapshot->bindings.size() == 1, "snapshot->bindings.size() == 1");

    huayan::Messaging::HyEmbeddedBus bus;
    huayan::Adapters::HyMockSparkplugAdapter adapter(&bus);
    huayan::Tags::HyTagService tagService;
    huayan::Binding::HyBindingService bindingService;
    CaptureBindingUpdates capture;

    bindingService.loadSnapshot(*snapshot);
    bindingService.addListener(&capture);
    tagService.addListener(&bindingService);
    bus.addListener(&tagService);

    adapter.publishSampleValue("demo.motor.current", 12.5);

    check(capture.updates.size() == 1, "capture.updates.size() == 1");
    const auto& update = capture.updates.front();
    check(update.pageId == "main", "update.pageId == 'main'");
    check(update.componentId == "motorCurrentText", "update.componentId == 'motorCurrentText'");
    check(update.propertyName == "text", "update.propertyName == 'text'");
    check(std::abs(huayan::Core::toDouble(update.value) - 12.5) < 0.0001, "std::abs(huayan::Core::toDouble(update.value) - 12.5) < 0.0001");

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}
