#pragma once

#include <map>
#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "huayan/domain/engineering/ProjectDocument.h"
#include "huayan/infrastructure/engineering/CanonicalProjectReader.h"

namespace huayan {
namespace runtime {
namespace s0 {

// S0 Reference Pump Runner (#2917 / #2908) — monitor-model contract.
// A non-implementation target user truthfully monitors running / fault /
// pressure / flow of the approved reference pump in the S0 Trial Bundle. The
// monitor model is derived deterministically from the approved canonical
// project; no hidden JSON / manual package repair is involved.

struct S0Metric {
    std::string name;         // tag name, e.g. "pump.pressure"
    std::string dataType;     // "bool" | "double"
    std::string unit;         // "" | "MPa" | "m3/h"
    std::string description;
};

struct S0Alarm {
    std::string id;
    std::string tagName;      // e.g. "pump.fault"
    std::string condition;    // canonical condition token (e.g. "greaterThan")
    double threshold = 0.0;
    std::string priority;     // low | medium | high | critical
    std::string message;
};

struct S0MonitorModel {
    std::vector<S0Metric> metrics;
    std::vector<S0Alarm> alarms;
};

/// Deterministically derive the S0 monitoring model from an approved canonical
/// reference project. Pure and side-effect free; reuses the #973 canonical
/// readers (extractTags / extractAlarmRules). Skips invalid tags and disabled
/// alarms so the derived model is exactly what the runtime should monitor.
[[nodiscard]] inline S0MonitorModel deriveS0MonitorModel(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    S0MonitorModel model;

    // Supplementary unit lookup: extractTags does not yet surface `unit`, so
    // read it directly from the opaque content.data JSON once.
    std::map<std::string, std::string> unitByName;
    {
        rapidjson::Document d;
        d.Parse(doc.content.data.data(), doc.content.data.size());
        if (!d.HasParseError() && d.IsObject() && d.HasMember("tags") && d["tags"].IsArray()) {
            for (const auto& v : d["tags"].GetArray()) {
                if (!v.IsObject()) continue;
                if (v.HasMember("name") && v["name"].IsString() &&
                    v.HasMember("unit") && v["unit"].IsString()) {
                    unitByName.emplace(
                        std::string(v["name"].GetString(), v["name"].GetStringLength()),
                        std::string(v["unit"].GetString(), v["unit"].GetStringLength()));
                }
            }
        }
    }

    for (const auto& tag : ::huayan::infrastructure::engineering::extractTags(doc)) {
        if (!tag.isValid) continue;
        S0Metric m;
        m.name = tag.name;
        m.dataType = tag.dataType;
        m.description = tag.description;
        auto it = unitByName.find(tag.name);
        if (it != unitByName.end()) m.unit = it->second;
        model.metrics.push_back(std::move(m));
    }

    for (const auto& rule : ::huayan::infrastructure::engineering::extractAlarmRules(doc)) {
        if (!rule.enabled) continue;
        S0Alarm a;
        a.id = rule.id;
        a.tagName = rule.tagName;
        a.condition = rule.condition;
        a.threshold = rule.threshold;
        a.priority = rule.priority;
        a.message = rule.message;
        model.alarms.push_back(std::move(a));
    }

    return model;
}

// S0 Local Runtime MQTT binding. Topic scheme aligns with the runtime wire
// convention (see tests/unit/test_runtime_mqtt_live_link.cpp):
//   huayan/v1/tags/<tagPath>
struct S0MqttBinding {
    std::string tagName;
    std::string topic;        // huayan/v1/tags/<tagPath>
    std::string dataType;     // "bool" | "double" — carried for wire ingest
    int qos = 1;
    std::string direction;    // "subscribe" — runtime ingests tag values
};

/// Deterministically derive the Local Runtime MQTT bindings for the S0 monitor
/// model. Each monitored metric is bound to the canonical runtime tag topic so
/// the Trial Bundle can subscribe and truthfully monitor live values. Pure.
[[nodiscard]] inline std::vector<S0MqttBinding> deriveS0MqttBindings(
    const S0MonitorModel& model)
{
    std::vector<S0MqttBinding> out;
    out.reserve(model.metrics.size());
    for (const auto& m : model.metrics) {
        S0MqttBinding b;
        b.tagName = m.name;
        b.topic = "huayan/v1/tags/" + m.name;
        b.dataType = m.dataType;
        b.qos = 1;
        b.direction = "subscribe";
        out.push_back(std::move(b));
    }
    return out;
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
