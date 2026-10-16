#include "RuntimeS0ExecutionPlan.h"

#include <array>
#include <map>
#include <set>
#include <string_view>
#include <utility>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace huayan::infrastructure::runtime {
namespace {
using rapidjson::Value;

std::string field(const Value& v, const char* key)
{
    if (!v.IsObject()) return {};
    const auto it = v.FindMember(key);
    if (it == v.MemberEnd() || !it->value.IsString()) return {};
    return std::string(it->value.GetString(), it->value.GetStringLength());
}

const Value* array(const Value& v, const char* key)
{
    if (!v.IsObject()) return nullptr;
    const auto it = v.FindMember(key);
    return it != v.MemberEnd() && it->value.IsArray() ? &it->value : nullptr;
}

RuntimeS0PlanResult fail(const char* diagnostic)
{
    RuntimeS0PlanResult result;
    result.diagnostic = diagnostic;
    return result;
}

constexpr std::array<std::pair<std::string_view,std::string_view>,4> kExpected{{
    {"pump.running","bool"},
    {"pump.fault","bool"},
    {"pump.pressure","double"},
    {"pump.flow","double"}
}};

bool isExpected(const std::string& tag, const std::string& type)
{
    for (const auto& [expected, expectedType] : kExpected) {
        if (expected == tag && expectedType == type) return true;
    }
    return false;
}

} // namespace

RuntimeS0PlanResult deriveS0ExecutionPlan(
    const AdmittedRuntimePackage& admitted,
    const ResolvedEnvironmentBindingSet& environment,
    const std::string& selectedProfileId)
{
    // The independent admission already checked the snapshot SHA-256 and
    // correspondence to the manifest, so we consume ONLY those approved bytes.
    if (admitted.packageId.empty() || admitted.packageDigest.empty()
        || admitted.snapshotId.empty()
        || selectedProfileId.empty()
        || environment.runtimeProfileId != selectedProfileId
        || environment.bindingSetId.empty() || environment.revision == 0
        || environment.nonSecretDigest.empty()) {
        return fail("selected runtime package/environment identities are incomplete");
    }
    if (admitted.environmentRequirements.size() != 1
        || admitted.environmentRequirements[0].requirementKey != "pump-source"
        || admitted.environmentRequirements[0].kind != "mqtt"
        || admitted.environmentRequirements[0].contract != "huayan.mqtt/1"
        || environment.bindings.size() != 1
        || environment.bindings[0].requirement.requirementKey != "pump-source"
        || environment.bindings[0].requirement.kind != "mqtt"
        || environment.bindings[0].requirement.contract != "huayan.mqtt/1") {
        return fail("S0 requires the explicit pump-source MQTT environment contract");
    }
    const auto& binding = environment.bindings[0].binding;
    const auto endpoint = binding.nonSecretValues.find("endpoint");
    if (!binding.enabled || binding.secretRef
        || binding.requirementKey != "pump-source"
        || binding.kind != "mqtt"
        || binding.nonSecretValues.size() != 1
        || endpoint == binding.nonSecretValues.end()
        || !std::string_view(endpoint->second).starts_with("tcp://")
        || !EnvironmentBindingResolver::acceptsMqttEndpoint(endpoint->second)) {
        return fail("S0 requires an approved non-secret tcp://host:port endpoint");
    }

    rapidjson::Document snapshot;
    snapshot.Parse(admitted.runtimeSnapshotJson.data(),
                   admitted.runtimeSnapshotJson.size());
    if (snapshot.HasParseError() || !snapshot.IsObject()
        || field(snapshot,"contract") != "huayan.runtime-snapshot/1"
        || field(snapshot,"snapshotId") != admitted.snapshotId
        || field(snapshot,"runtimeMarker").empty()) {
        return fail("admitted S0 RuntimeSnapshot identity is invalid");
    }
    const auto* objects = array(snapshot,"objects");
    const auto* bindings = array(snapshot,"bindings");
    const auto* connections = array(snapshot,"dataConnections");
    if (!objects || objects->Size() != 1
        || !bindings || bindings->Size() != 4
        || !connections || connections->Size() != 1) {
        return fail("S0 snapshot must contain one reference pump, four bindings and one MQTT data connection");
    }

    const auto& object = (*objects)[0];
    if (field(object,"id") != "reference-pump"
        || field(object,"type") != "reference-pump/1") {
        return fail("S0 snapshot object must be the approved reference-pump/1");
    }
    const auto* tags = array(object,"tags");
    if (!tags || tags->Size() != 4)
        return fail("S0 reference-pump/1 must declare four typed tags");
    std::set<std::string> declared;
    for (const auto& tag : tags->GetArray()) {
        const auto name = field(tag,"name");
        const auto type = field(tag,"dataType");
        if (!isExpected(name,type) || !declared.insert(name).second)
            return fail("S0 object contains a missing, duplicate or unsupported tag");
    }
    if (declared.size() != 4)
        return fail("S0 object does not declare all four required tag identities");

    const auto& connection = (*connections)[0];
    if (field(connection,"requirementKey") != "pump-source"
        || field(connection,"kind") != "mqtt") {
        return fail("S0 data connection is not the approved pump-source MQTT requirement");
    }

    std::map<std::string,RuntimeS0MetricBinding> routes;
    for (const auto& entry : bindings->GetArray()) {
        const auto name = field(entry,"tagName");
        const auto type = field(entry,"dataType");
        const auto topic = field(entry,"topic");
        const auto requirement = field(entry,"requirementKey");
        if (!isExpected(name,type)
            || !declared.contains(name)
            || requirement != "pump-source"
            || topic != "huayan/v1/tags/" + name
            || !routes.emplace(name, RuntimeS0MetricBinding{name,type,topic}).second) {
            return fail("S0 MQTT tag binding is unsupported, duplicated or not source-bound");
        }
    }
    if (routes.size() != 4)
        return fail("S0 MQTT plan has incomplete routed tags");

    RuntimeS0PlanResult result;
    result.ready = true;
    result.plan.packageId = admitted.packageId;
    result.plan.packageDigest = admitted.packageDigest;
    result.plan.snapshotId = admitted.snapshotId;
    result.plan.runtimeMarker = field(snapshot,"runtimeMarker");
    result.plan.profileId = selectedProfileId;
    result.plan.bindingSetId = environment.bindingSetId;
    result.plan.bindingRevision = environment.revision;
    result.plan.bindingDigest = environment.nonSecretDigest;
    result.plan.mqttEndpoint = endpoint->second;
    for (const auto& [name, route] : routes)
        result.plan.metrics.push_back(route);
    return result;
}

std::string serializeS0ExecutionPlan(const RuntimeS0ExecutionPlan& plan)
{
    rapidjson::StringBuffer bytes;
    rapidjson::Writer<rapidjson::StringBuffer> w(bytes);
    w.StartObject();
    w.Key("contract");w.String("huayan.runtime-s0-execution-plan/1");
    w.Key("packageId");w.String(plan.packageId.c_str());
    w.Key("packageDigest");w.String(plan.packageDigest.c_str());
    w.Key("snapshotId");w.String(plan.snapshotId.c_str());
    w.Key("runtimeMarker");w.String(plan.runtimeMarker.c_str());
    w.Key("runtimeProfileId");w.String(plan.profileId.c_str());
    w.Key("bindingSetId");w.String(plan.bindingSetId.c_str());
    w.Key("bindingRevision");w.Uint64(plan.bindingRevision);
    w.Key("bindingDigest");w.String(plan.bindingDigest.c_str());
    w.Key("mqttEndpoint");w.String(plan.mqttEndpoint.c_str());
    w.Key("metrics");w.StartArray();
    for (const auto& metric : plan.metrics) {
        w.StartObject();
        w.Key("tagName");w.String(metric.tagName.c_str());
        w.Key("dataType");w.String(metric.dataType.c_str());
        w.Key("topic");w.String(metric.topic.c_str());
        w.EndObject();
    }
    w.EndArray();
    w.EndObject();
    return std::string(bytes.GetString(),bytes.GetSize());
}
} // namespace huayan::infrastructure::runtime
