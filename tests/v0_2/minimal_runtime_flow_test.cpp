#include "../../src/domain/project-model/HyProjectModelEngine.h"
#include "../../src/domain/project-model/HyProjectDocument.h"
#include "../../src/domain/project-model/HyRuntimeModelSnapshot.h"
#include "../../src/messaging/bus/HyEmbeddedBus.h"
#include "../../src/adapters/mock-sparkplug/HyMockSparkplugAdapter.h"
#include "../../src/domain/tags/HyTagService.h"
#include "../../src/domain/binding/HyBindingService.h"
#include "../../src/domain/binding/HyBindingUpdate.h"
#include "huayan/core/HyValue.h"

#include <cassert>
#include <cmath>
#include <vector>

class CaptureBindingUpdates : public Huayan::Binding::HyBindingUpdateListener {
public:
    void onBindingUpdated(const Huayan::Binding::HyBindingUpdate& update) override
    {
        updates.push_back(update);
    }

    std::vector<Huayan::Binding::HyBindingUpdate> updates;
};

int main()
{
    Huayan::Project::HyProjectDocument doc;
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

    Huayan::Project::HyProjectModelEngine engine;
    assert(engine.validateProject(doc));
    auto snapshot = engine.buildRuntimeSnapshot(doc);
    assert(snapshot);
    assert(snapshot->bindings.size() == 1);

    Huayan::Messaging::HyEmbeddedBus bus;
    Huayan::Adapters::HyMockSparkplugAdapter adapter(&bus);
    Huayan::Tags::HyTagService tagService;
    Huayan::Binding::HyBindingService bindingService;
    CaptureBindingUpdates capture;

    bindingService.loadSnapshot(*snapshot);
    bindingService.addListener(&capture);
    tagService.addListener(&bindingService);
    bus.addListener(&tagService);

    adapter.publishSampleValue("demo.motor.current", 12.5);

    assert(capture.updates.size() == 1);
    const auto& update = capture.updates.front();
    assert(update.pageId == "main");
    assert(update.componentId == "motorCurrentText");
    assert(update.propertyName == "text");
    assert(std::abs(Huayan::Core::toDouble(update.value) - 12.5) < 0.0001);

    return 0;
}
