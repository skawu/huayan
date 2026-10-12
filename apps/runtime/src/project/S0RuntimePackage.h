#pragma once

#include <string>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "huayan/domain/engineering/PackageModels.h"
#include "huayan/domain/engineering/ProjectDocument.h"
#include "project/S0MonitorModel.h"

namespace huayan {
namespace runtime {
namespace s0 {

/// Options for S0 RuntimePackage construction.
struct S0PackageOptions {
    std::string author = "s0-runner";  // -> RuntimePackage.createdBy
};

/// Deterministically build the S0 RuntimePackage from the approved canonical
/// reference project. The package manifestJson carries the S0 monitoring truth
/// (4 metrics + 2 alarms) and their Local Runtime MQTT bindings, so the Trial
/// Bundle can unpack and truthfully monitor running / fault / pressure / flow
/// with no manual repair. Pure with respect to `doc`: same project -> same
/// package (ignoring createdAt).
///
/// This is the S0 canonical-doc based build path (distinct from the legacy
/// snapshot path buildRuntimePackage); S0 consumes the approved canonical
/// ProjectDocument directly.
[[nodiscard]] inline ::huayan::domain::engineering::RuntimePackage buildS0RuntimePackage(
    const ::huayan::domain::engineering::ProjectDocument& doc,
    const S0PackageOptions& opts = {})
{
    const auto model = deriveS0MonitorModel(doc);
    const auto bindings = deriveS0MqttBindings(model);

    ::huayan::domain::engineering::RuntimePackage pkg;
    pkg.packageId = "s0-" + doc.metadata.id.value;
    pkg.packageVersion = "1.0.0";
    pkg.status = "built";
    pkg.projectId = doc.metadata.id.value;
    pkg.createdBy = opts.author;

    rapidjson::Document m(rapidjson::kObjectType);
    auto& alloc = m.GetAllocator();
    m.AddMember("schema", rapidjson::Value("s0-runtime-package/1.0"), alloc);
    m.AddMember("projectId",
                rapidjson::Value(doc.metadata.id.value.c_str(), alloc), alloc);
    m.AddMember("projectName",
                rapidjson::Value(doc.metadata.name.c_str(), alloc), alloc);

    rapidjson::Value metrics(rapidjson::kArrayType);
    for (const auto& mt : model.metrics) {
        rapidjson::Value o(rapidjson::kObjectType);
        o.AddMember("name", rapidjson::Value(mt.name.c_str(), alloc), alloc);
        o.AddMember("dataType", rapidjson::Value(mt.dataType.c_str(), alloc), alloc);
        o.AddMember("unit", rapidjson::Value(mt.unit.c_str(), alloc), alloc);
        metrics.PushBack(o, alloc);
    }
    m.AddMember("metrics", metrics, alloc);

    rapidjson::Value alarms(rapidjson::kArrayType);
    for (const auto& a : model.alarms) {
        rapidjson::Value o(rapidjson::kObjectType);
        o.AddMember("id", rapidjson::Value(a.id.c_str(), alloc), alloc);
        o.AddMember("tagName", rapidjson::Value(a.tagName.c_str(), alloc), alloc);
        o.AddMember("condition", rapidjson::Value(a.condition.c_str(), alloc), alloc);
        o.AddMember("threshold", rapidjson::Value(a.threshold), alloc);
        o.AddMember("priority", rapidjson::Value(a.priority.c_str(), alloc), alloc);
        alarms.PushBack(o, alloc);
    }
    m.AddMember("alarms", alarms, alloc);

    rapidjson::Value bt(rapidjson::kArrayType);
    for (const auto& b : bindings) {
        rapidjson::Value o(rapidjson::kObjectType);
        o.AddMember("tagName", rapidjson::Value(b.tagName.c_str(), alloc), alloc);
        o.AddMember("topic", rapidjson::Value(b.topic.c_str(), alloc), alloc);
        o.AddMember("qos", rapidjson::Value(b.qos), alloc);
        o.AddMember("direction", rapidjson::Value(b.direction.c_str(), alloc), alloc);
        bt.PushBack(o, alloc);
    }
    m.AddMember("mqttBindings", bt, alloc);

    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    m.Accept(w);
    pkg.manifestJson = std::string(buf.GetString(), buf.GetSize());

    // Frozen model bundle: carry the canonical data slot (tags) for portability.
    pkg.modelBundleJson = doc.content.data;
    return pkg;
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
