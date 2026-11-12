// TD-16 / #2719：gateway MQTT flow 行为回归。
//
// 本测试**必须**在 Debug 与 Release/NDEBUG 下同样具备判失败能力。
// 旧实现使用 C `assert()` 且恒 `return 0`：在 `NDEBUG`（Release）下断言被编译掉，
// 测试退化为**无条件 PASS**（假绿），无法作为 V0.0 质量门禁证据。
// 现改为本仓既有的显式判失败模式：逐条 check() + 失败计数 + 非零退出码。
#include "../../src/model/project-model/hy_project_model_engine.h"
#include "../../src/model/project-model/hy_project_document.h"
#include "../../src/model/project-model/hy_runtime_model_snapshot.h"
#include "../../src/messaging/bus/hy_embedded_bus.h"
#include "../../src/gateways/core/hy_gateway_runtime.h"
#include "../../src/gateways/adapters/mqtt/hy_mqtt_adapter.h"
#include "../../src/tags/hy_tag_service.h"
#include "../../src/binding/hy_binding_service.h"
#include "../../src/binding/hy_binding_update.h"
#include "../../src/platform/common/hy_value.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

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

class CaptureBindingUpdates : public huayan::Binding::HyBindingUpdateListener {
public:
    void onBindingUpdated(const huayan::Binding::HyBindingUpdate& update) override
    {
        updates.push_back(update);
    }

    std::vector<huayan::Binding::HyBindingUpdate> updates;
};

int main()
{
    std::printf("== gateway MQTT flow behaviour regression (TD-16 / #2719) ==\n");

    huayan::Project::HyProjectDocument doc;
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

    huayan::Project::HyProjectModelEngine engine;
    auto snapshot = engine.buildRuntimeSnapshot(doc);
    check(snapshot != nullptr,
          "runtime snapshot is built from the project document");

    huayan::Messaging::HyEmbeddedBus bus;
    huayan::Gateway::HyGatewayRuntime gatewayRuntime(&bus);
    auto* mqttAdapter = new huayan::Gateway::Adapters::HyMqttAdapter();
    gatewayRuntime.addAdapter(std::unique_ptr<huayan::Gateway::HyGatewayAdapter>(mqttAdapter));

    huayan::Tags::HyTagService tagService;
    huayan::Binding::HyBindingService bindingService;
    CaptureBindingUpdates capture;

    bindingService.loadSnapshot(*snapshot);
    bindingService.addListener(&capture);
    tagService.addListener(&bindingService);
    bus.addListener(&tagService);

    gatewayRuntime.start();
    mqttAdapter->ingestPointValue("mqtt-device", "mqtt-device.motor.current", 18.75);

    // 单条 MQTT 样本必须恰好产生一次绑定更新（多/少都失败）
    check(capture.updates.size() == 1,
          "one MQTT point value produces exactly one binding update");

    if (capture.updates.size() == 1) {
        const auto& update = capture.updates.front();
        check(update.pageId == "main",
              "binding update targets page 'main'");
        check(update.componentId == "motorCurrentText",
              "binding update targets component 'motorCurrentText'");
        check(update.propertyName == "text",
              "binding update targets property 'text'");
        check(std::abs(huayan::Core::toDouble(update.value) - 18.75) < 0.0001,
              "binding update carries the ingested value 18.75");
    }

    gatewayRuntime.stop();

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}
