#include "../../src/domain/project-model/HyProjectModelEngine.h"
#include "../../src/domain/project-model/HyProjectDocument.h"
#include "../../src/domain/project-model/HyRuntimeModelSnapshot.h"
#include "../../src/messaging/bus/HyEmbeddedBus.h"
#include "../../src/gateways/core/HyGatewayRuntime.h"
#include "../../src/gateways/adapters/mqtt/HyMqttAdapter.h"
#include "../../src/domain/tags/HyTagService.h"
#include "../../src/domain/binding/HyBindingService.h"
#include "../../src/domain/binding/HyBindingUpdate.h"
#include "huayan/core/HyValue.h"

#include <cassert>
#include <cmath>
#include <memory>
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
    doc.projectId = "gateway-demo-project";
    doc.name = "Gateway Demo Project";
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

    Huayan::Messaging::HyEmbeddedBus bus;
    Huayan::Gateway::HyGatewayRuntime gatewayRuntime(&bus);
    auto* mqttAdapter = new Huayan::Gateway::Adapters::HyMqttAdapter();
    gatewayRuntime.addAdapter(std::unique_ptr<Huayan::Gateway::HyGatewayAdapter>(mqttAdapter));

    Huayan::Tags::HyTagService tagService;
    Huayan::Binding::HyBindingService bindingService;
    CaptureBindingUpdates capture;

    bindingService.loadSnapshot(*snapshot);
    bindingService.addListener(&capture);
    tagService.addListener(&bindingService);
    bus.addListener(&tagService);

    gatewayRuntime.start();
    mqttAdapter->ingestPointValue("mqtt-device", "mqtt-device.motor.current", 18.75);

    assert(capture.updates.size() == 1);
    const auto& update = capture.updates.front();
    assert(update.pageId == "main");
    assert(update.componentId == "motorCurrentText");
    assert(update.propertyName == "text");
    assert(std::abs(Huayan::Core::toDouble(update.value) - 18.75) < 0.0001);

    gatewayRuntime.stop();
    return 0;
}
