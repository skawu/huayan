#include "EnvironmentBindingResolver.h"

#include "RuntimePackageAdmission.h"
#include "huayan/runtime/messaging/MqttEndpointQualification.h"

#include <rapidjson/document.h>

#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>

namespace huayan::infrastructure::runtime {
namespace {

namespace msg = huayan::runtime::messaging;

std::optional<std::string> stringMember(const rapidjson::Value& value, const char* name)
{
    const auto it = value.FindMember(name);
    if (it == value.MemberEnd() || !it->value.IsString()) return std::nullopt;
    return std::string(it->value.GetString(), it->value.GetStringLength());
}

std::optional<std::uint64_t> uintMember(const rapidjson::Value& value, const char* name)
{
    const auto it = value.FindMember(name);
    if (it == value.MemberEnd() || !it->value.IsUint64()) return std::nullopt;
    return it->value.GetUint64();
}

bool boolMember(const rapidjson::Value& value, const char* name, bool defaultValue)
{
    const auto it = value.FindMember(name);
    if (it == value.MemberEnd() || !it->value.IsBool()) return defaultValue;
    return it->value.GetBool();
}

std::optional<EnvironmentBinding> parseBinding(const rapidjson::Value& value)
{
    if (!value.IsObject()) return std::nullopt;
    const auto key = stringMember(value, "requirementKey");
    const auto kind = stringMember(value, "kind");
    if (!key || key->empty()) return std::nullopt;
    EnvironmentBinding binding;
    binding.requirementKey = *key;
    binding.kind = kind.value_or(std::string{});
    binding.enabled = boolMember(value, "enabled", false);
    if (binding.kind == "mqtt") {
        std::set<std::string_view> fieldNames;
        for (const auto& field : value.GetObject()) {
            const std::string_view name(field.name.GetString(), field.name.GetStringLength());
            if (!fieldNames.insert(name).second
                || (name != "requirementKey" && name != "kind" && name != "enabled"
                    && name != "nonSecretValues" && name != "secretRef"))
                return std::nullopt;
        }
    }
    if (const auto it = value.FindMember("nonSecretValues"); it != value.MemberEnd() && it->value.IsObject()) {
        for (const auto& m : it->value.GetObject()) {
            if (m.value.IsString()) {
                const bool inserted = binding.nonSecretValues.emplace(
                    std::string(m.name.GetString(), m.name.GetStringLength()),
                    std::string(m.value.GetString(), m.value.GetStringLength())).second;
                if (!inserted && binding.kind == "mqtt") return std::nullopt;
            } else if (binding.kind == "mqtt") {
                return std::nullopt;
            }
        }
    }
    if (const auto it = value.FindMember("secretRef"); it != value.MemberEnd()) {
        if (it->value.IsString()) {
            binding.secretRef = std::string(it->value.GetString(), it->value.GetStringLength());
        } else if (binding.kind == "mqtt") {
            return std::nullopt;
        }
    }
    return binding;
}

bool parseBindingSet(const std::string& bytes, EnvironmentBindingSet& out, std::string& diag)
{
    rapidjson::Document doc;
    doc.Parse(bytes.data(), bytes.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        diag = "binding set file is not valid JSON";
        return false;
    }
    std::set<std::string_view> fields;
    for (const auto& field : doc.GetObject()) {
        const std::string_view name(field.name.GetString(), field.name.GetStringLength());
        if (!fields.insert(name).second
            || (name != "contract" && name != "bindingSetId" && name != "revision"
                && name != "runtimeProfileId" && name != "updatedAt" && name != "bindings")) {
            diag = "unsupported or duplicate EnvironmentBindingSet field";
            return false;
        }
    }
    const auto contract = stringMember(doc, "contract");
    if (!contract || *contract != "huayan.environment-binding-set/1") {
        diag = "unsupported or missing EnvironmentBindingSet contract";
        return false;
    }
    const auto id = stringMember(doc, "bindingSetId");
    const auto rev = uintMember(doc, "revision");
    const auto profile = stringMember(doc, "runtimeProfileId");
    if (!id || id->empty() || !rev || *rev == 0 || !profile || profile->empty()) {
        diag = "binding set is missing bindingSetId/revision/runtimeProfileId";
        return false;
    }
    out.bindingSetId = *id;
    out.revision = *rev;
    out.runtimeProfileId = *profile;
    out.updatedAt = stringMember(doc, "updatedAt").value_or(std::string{});
    const auto it = doc.FindMember("bindings");
    if (it == doc.MemberEnd() || !it->value.IsArray()) {
        diag = "binding set has no bindings array";
        return false;
    }
    std::set<std::string> bindingKeys;
    for (const auto& b : it->value.GetArray()) {
        const auto binding = parseBinding(b);
        if (!binding) {
            diag = "binding set contains an invalid binding entry";
            return false;
        }
        if (!bindingKeys.insert(binding->requirementKey).second) {
            diag = "binding set contains duplicate requirementKey";
            return false;
        }
        out.bindings.push_back(*binding);
    }
    return true;
}

// Deterministic, secret-free digest of a binding set. Used to detect binding-set
// revision/configuration drift between production and recovery.
std::string computeNonSecretDigest(const EnvironmentBindingSet& set)
{
    std::ostringstream canonical;
    canonical << "bindingSetId=" << set.bindingSetId
              << "|revision=" << set.revision
              << "|runtimeProfileId=" << set.runtimeProfileId;
    std::vector<EnvironmentBinding> sorted = set.bindings;
    std::sort(sorted.begin(), sorted.end(),
              [](const EnvironmentBinding& a, const EnvironmentBinding& b) {
                  return a.requirementKey < b.requirementKey;
              });
    for (const auto& b : sorted) {
        canonical << "|" << b.requirementKey << ":" << b.kind << ":" << (b.enabled ? 1 : 0);
        std::map<std::string, std::string> values(b.nonSecretValues.begin(), b.nonSecretValues.end());
        for (const auto& [k, v] : values) {
            canonical << ":" << k << "=" << v;
        }
    }
    return RuntimePackageAdmission::sha256Hex(canonical.str());
}

}  // namespace

std::string EnvironmentBindingResolver::nonSecretDigest(const EnvironmentBindingSet& bindingSet)
{
    return computeNonSecretDigest(bindingSet);
}

bool EnvironmentBindingResolver::acceptsMqttEndpoint(std::string_view endpoint)
{
    // Legacy external-only helper now shares the actual production qualifier.
    // The formal binding path still permits explicitly approved site-local
    // endpoints; this helper does not grant authority.
    if (!endpoint.starts_with("mqtt://")
        || msg::qualifyMqttEndpoint(endpoint) != msg::MqttEndpointQualification::PlainSupported)
        return false;
    const auto schemeEnd = endpoint.find("://");
    const auto hostPort = endpoint.substr(schemeEnd + 3);
    const auto host = hostPort.substr(0, hostPort.find(':'));
    return host != "localhost" && host != "127.0.0.1" && host != "0.0.0.0";
}

bool EnvironmentBindingResolver::authorizesSingleMqttBroker(
    const ResolvedEnvironmentBindingSet& resolved, std::string_view broker) noexcept
{
    if (msg::qualifyMqttEndpoint(broker) != msg::MqttEndpointQualification::PlainSupported) return false;
    bool matched = false;
    for (const auto& item : resolved.bindings) {
        // Match the formal RuntimePackage requirement contract, NOT a
        // test-only mqttEndpoint/host/port representation.
        if (item.requirement.kind != "mqtt") continue;
        if (item.requirement.contract != "huayan.mqtt/1"
            || item.binding.kind != "mqtt" || !item.binding.enabled
            || item.binding.secretRef.has_value()
            || item.binding.nonSecretValues.size() != 1) {
            return false;
        }
        const auto endpoint = item.binding.nonSecretValues.find("endpoint");
        if (endpoint == item.binding.nonSecretValues.end()
            || endpoint->second != broker) {
            return false;
        }
        matched = true;
    }
    return matched;
}

EnvironmentBindingResolutionResult EnvironmentBindingResolver::resolveFile(
    const std::vector<RuntimeEnvironmentRequirement>& requirements,
    const std::filesystem::path& bindingSetPath,
    const std::string& expectedRuntimeProfileId) const
{
    EnvironmentBindingResolutionResult result;
    ResolvedEnvironmentBindingSet candidate;
    EnvironmentBindingSet set;

    std::ifstream in(bindingSetPath, std::ios::binary);
    if (!in) {
        result.diagnostics.push_back({"BINDING_SET_UNREADABLE", "cannot open binding set file",
                                      bindingSetPath.string()});
        return result;
    }
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    std::string diag;
    if (!parseBindingSet(bytes, set, diag)) {
        result.diagnostics.push_back({"BINDING_SET_INVALID", diag, bindingSetPath.string()});
        return result;
    }

    if (!expectedRuntimeProfileId.empty() && set.runtimeProfileId != expectedRuntimeProfileId) {
        result.diagnostics.push_back({"BINDING_SET_PROFILE_MISMATCH",
                                      "binding set profile '" + set.runtimeProfileId
                                          + "' does not match expected '"
                                          + expectedRuntimeProfileId + "'",
                                      bindingSetPath.string()});
        return result;
    }

    // Each immutable package environment requirement must be satisfied by exactly one
    // enabled binding. No localhost/mock/default substitution is performed.
    for (const auto& requirement : requirements) {
        const auto it = std::find_if(set.bindings.begin(), set.bindings.end(),
                                     [&](const EnvironmentBinding& b) {
                                         return b.requirementKey == requirement.requirementKey
                                             && b.kind == requirement.kind && b.enabled;
                                     });
        if (it == set.bindings.end()) {
            result.diagnostics.push_back({"ENVIRONMENT_REQUIREMENT_UNBINDABLE",
                                          "requirement '" + requirement.requirementKey
                                              + "' is not satisfied by the binding set",
                                          requirement.requirementKey});
            continue;
        }
        // Real formal packages require mqtt / huayan.mqtt/1 with one
        // explicit MQTT endpoint. A host/port-only test fixture is not the
        // accepted Runtime binding contract. No secret provider is currently
        // installed in this native boundary, so secretRef must fail closed.
        if (requirement.kind == "mqtt" && requirement.contract == "huayan.mqtt/1") {
            const auto endpoint = it->nonSecretValues.find("endpoint");
            const auto eligibility = msg::qualifyMqttEndpoint(
                endpoint == it->nonSecretValues.end() ? std::string_view{} : std::string_view(endpoint->second));
            if (eligibility != msg::MqttEndpointQualification::PlainSupported) {
                result.diagnostics.push_back({
                    msg::mqttEndpointQualificationCode(eligibility),
                    "mqtt/huayan.mqtt/1 endpoint rejected; no connection authorized",
                    requirement.requirementKey});
                continue;
            }
            if (it->secretRef.has_value()) {
                result.diagnostics.push_back({
                    "MQTT_SECRET_UNRESOLVED",
                    "mqtt/huayan.mqtt/1 has no installed secret provider; no connection authorized",
                    requirement.requirementKey});
                continue;
            }
            if (it->nonSecretValues.size() != 1) {
                result.diagnostics.push_back({
                    "MQTT_SECURITY_MODE_UNSUPPORTED",
                    "mqtt/huayan.mqtt/1 supports only the endpoint field; options must not be ignored",
                    requirement.requirementKey});
                continue;
            }
        }
        if (requirement.contract == "secret" && !it->secretRef) {
            result.diagnostics.push_back({"ENVIRONMENT_SECRET_UNRESOLVED",
                                          "requirement '" + requirement.requirementKey
                                              + "' needs a secret but binding has no secretRef",
                                          requirement.requirementKey});
            continue;
        }
        ResolvedEnvironmentBinding resolved;
        resolved.requirement = requirement;
        resolved.binding = *it;
        candidate.bindings.push_back(std::move(resolved));
    }

    if (!result.diagnostics.empty()) {
        return result;
    }

    candidate.bindingSetId = set.bindingSetId;
    candidate.revision = set.revision;
    candidate.runtimeProfileId = set.runtimeProfileId;
    candidate.nonSecretDigest = computeNonSecretDigest(set);
    result.bindingSet = std::move(candidate);
    result.resolved = true;
    return result;
}

}  // namespace huayan::infrastructure::runtime
