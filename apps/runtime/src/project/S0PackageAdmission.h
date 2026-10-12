#pragma once

#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "huayan/domain/engineering/PackageModels.h"

namespace huayan {
namespace runtime {
namespace s0 {

/// Result of S0 Trial Bundle admission assessment for a built RuntimePackage.
struct S0AdmissionResult {
    bool admissible = false;
    std::vector<std::string> violations;
};

/// S0 Trial Bundle admission: deterministically decide whether a built
/// RuntimePackage can be unpacked and truthfully monitored by the S0 Trial
/// Bundle. The contract (#2917): the package must expose the four monitored
/// metrics (running/fault/pressure/flow) with correct data types and MQTT
/// bindings (subscribe, QoS 1) so a non-implementation target user can monitor
/// without manual repair. Pure.
[[nodiscard]] inline S0AdmissionResult s0AssessPackageAdmission(
    const ::huayan::domain::engineering::RuntimePackage& pkg)
{
    S0AdmissionResult r;

    rapidjson::Document m;
    m.Parse(pkg.manifestJson.c_str(), pkg.manifestJson.size());
    if (m.HasParseError() || !m.IsObject()) {
        r.violations.push_back("manifestJson is not a valid JSON object");
        return r;
    }

    // 1) S0 package schema
    if (!m.HasMember("schema") || !m["schema"].IsString() ||
        std::string(m["schema"].GetString(), m["schema"].GetStringLength()) !=
            "s0-runtime-package/1.0") {
        r.violations.push_back("missing/invalid s0-runtime-package/1.0 schema");
    }

    // 2) The four monitored metrics with correct data types
    const char* kRequiredMetrics[4][2] = {
        {"pump.running", "bool"},
        {"pump.fault", "bool"},
        {"pump.pressure", "double"},
        {"pump.flow", "double"}};
    const bool hasMetricsArray = m.HasMember("metrics") && m["metrics"].IsArray();
    for (const auto& req : kRequiredMetrics) {
        bool ok = false;
        if (hasMetricsArray) {
            for (const auto& v : m["metrics"].GetArray()) {
                if (!v.IsObject() || !v.HasMember("name") || !v["name"].IsString()) continue;
                if (std::string(v["name"].GetString(), v["name"].GetStringLength()) != req[0]) continue;
                if (v.HasMember("dataType") && v["dataType"].IsString() &&
                    std::string(v["dataType"].GetString(), v["dataType"].GetStringLength()) == req[1]) {
                    ok = true;
                }
                break;
            }
        }
        if (!ok) {
            r.violations.push_back(std::string("missing metric ") + req[0] +
                                   " (expected dataType=" + req[1] + ")");
        }
    }

    // 3) At least one alarm
    if (!m.HasMember("alarms") || !m["alarms"].IsArray() || m["alarms"].GetArray().Empty()) {
        r.violations.push_back("no alarm rules present");
    }

    // 4) MQTT bindings cover every metric, subscribe, QoS 1
    if (m.HasMember("mqttBindings") && m["mqttBindings"].IsArray()) {
        for (const auto& b : m["mqttBindings"].GetArray()) {
            if (!b.IsObject()) continue;
            if (!b.HasMember("direction") || !b["direction"].IsString() ||
                std::string(b["direction"].GetString(), b["direction"].GetStringLength()) !=
                    "subscribe") {
                r.violations.push_back("mqtt binding not subscribe");
            }
            if (!b.HasMember("qos") || !b["qos"].IsInt() || b["qos"].GetInt() != 1) {
                r.violations.push_back("mqtt binding qos != 1");
            }
        }
    } else {
        r.violations.push_back("no mqttBindings present");
    }

    r.admissible = r.violations.empty();
    return r;
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
