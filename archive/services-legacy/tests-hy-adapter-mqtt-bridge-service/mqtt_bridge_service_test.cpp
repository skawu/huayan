#include "../../../services/hy-adapter-mqtt-bridge-service/src/HyMqttBridgeService.h"
#include "../../../src/model/project-model/HyProjectModelEngine.h"
#include "../../../src/model/project-model/HyProjectDocument.h"
#include "../../../src/tags/HyTagService.h"
#include "../../../src/binding/HyBindingService.h"
#include "../../../src/platform/common/HyValue.h"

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
    Huayan::Services::HyMqttBridgeService service;
    assert(!service.isRunning());
    assert(service.adapter() != nullptr);

    Huayan::Project::HyProjectDocument doc;
    doc.projectId = "mqtt-bridge-service-test";
    doc.name = "MQTT Bridge Service Test";
    doc.schemaVersion = "0.2";
    doc.pages.push_back({"main", "Main"});
    doc.tags.push_back({"mqtt-device.motor.current", "Motor Current", "double"});
    doc.bindings.push_back({
        "binding-1",
        "mqtt-device.motor.current",
        "main",
        "motorCurrentText",
        "text"
    });

    Huayan::Project::HyProjectModelEngine engine;
    auto snapshot = engine.buildRuntimeSnapshot(doc);
    assert(snapshot);

    Huayan::Tags::HyTagService tagService;
    Huayan::Binding::HyBindingService bindingService;
    CaptureBindingUpdates capture;

    bindingService.loadSnapshot(*snapshot);
    bindingService.addListener(&capture);
    tagService.addListener(&bindingService);
    service.bus().addListener(&tagService);

    service.start();
    assert(service.isRunning());

    service.adapter()->ingestPointValue("mqtt-device", "mqtt-device.motor.current", 21.5);

    assert(capture.updates.size() == 1);
    const auto& update = capture.updates.front();
    assert(update.pageId == "main");
    assert(update.componentId == "motorCurrentText");
    assert(update.propertyName == "text");
    assert(std::abs(Huayan::Core::toDouble(update.value) - 21.5) < 0.0001);

    service.stop();
    assert(!service.isRunning());
    return 0;
}
