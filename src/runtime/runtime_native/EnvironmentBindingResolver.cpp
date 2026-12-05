#include "EnvironmentBindingResolver.h"

#include "RuntimePackageAdmission.h"

#include <rapidjson/document.h>

#include <algorithm>
#include <charconv>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>

namespace huayan::infrastructure::runtime {
namespace {

// Formal MQTT environment contract: an explicit, unambiguous endpoint.
// The native runtime currently implements tcp:// and mqtt:// host:port.
// Localhost is allowed ONLY when explicitly selected in an authorized
// site-local binding set; it must never be silently substituted.
bool isExplicitMqttBroker(std::string_view endpoint)
{
    constexpr std::string_view tcp = "tcp://";
    constexpr std::string_view mqtt = "mqtt://";
    std::string_view hostPort;
    if (endpoint.substr(0, tcp.size()) == tcp) hostPort = endpoint.substr(tcp.size());
    else if (endpoint.substr(0, mqtt.size()) == mqtt) hostPort = endpoint.substr(mqtt.size());
    else return false;
    if (hostPort.empty() || hostPort.find_first_of("/?#@") != std::string_view::npos) {
        return false;
    }
    const auto colon = hostPort.rfind(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 == hostPort.size()) {
        return false;
    }
    // The current bridge does not implement IPv6 host authority parsing.
    const auto host = hostPort.substr(0, colon);
    if (host.find(':') != std::string_view::npos || host.find_first_of(" \t") != std::string_view::npos) {
        return false;
    }
    const auto portText = hostPort.substr(colon + 1);
    unsigned int port = 0;
    const auto parsed = std::from_chars(
        portText.data(), portText.data() + portText.size(), port);
    return parsed.ec == std::errc{} && parsed.ptr == portText.data() + portText.size()
        && port >= 1 && port <= 65535;
}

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
    if (const auto it = value.FindMember("nonSecretValues"); it != value.MemberEnd() && it->value.IsObject()) {
        for (const auto& m : it->value.GetObject()) {
            if (m.value.IsString()) {
                binding.nonSecretValues.emplace(std::string(m.name.GetString(), m.name.GetStringLength()),
                                                std::string(m.value.GetString(), m.value.GetStringLength()));
            }
        }
    }
    if (const auto it = value.FindMember("secretRef"); it != value.MemberEnd() && it->value.IsString()) {
        binding.secretRef = std::string(it->value.GetString(), it->value.GetStringLength());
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
    // #1404: only explicit external mqtt(s):// endpoints are accepted; localhost /
    // mock / default placeholders are never substituted for an absent binding.
    const std::string e(endpoint);
    const bool secure = e.rfind("mqtts://", 0) == 0;
    const bool plain = e.rfind("mqtt://", 0) == 0;
    if (!secure && !plain) return false;
    const std::string body = e.substr(secure ? 8 : 7);
    const auto at = body.find('@');
    const std::string hostPort = at == std::string::npos ? body : body.substr(at + 1);
    const std::string host = hostPort.substr(0, hostPort.find(':'));
    if (host.empty()) return false;
    if (host == "localhost" || host == "127.0.0.1" || host == "0.0.0.0") return false;
    return true;
}

bool EnvironmentBindingResolver::authorizesSingleMqttBroker(
    const ResolvedEnvironmentBindingSet& resolved, std::string_view broker) noexcept
{
    if (broker.empty()) return false;
    bool matched = false;
    for (const auto& item : resolved.bindings) {
        // Match the formal RuntimePackage requirement contract, NOT a
        // test-only mqttEndpoint/host/port representation.
        if (item.requirement.kind != "mqtt") continue;
        if (item.requirement.contract != "huayan.mqtt/1"
            || item.binding.kind != "mqtt" || !item.binding.enabled) {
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
    result.bindingSet = ResolvedEnvironmentBindingSet{};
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
            const bool explicitBroker = endpoint != it->nonSecretValues.end()
                && isExplicitMqttBroker(endpoint->second);
            if (!explicitBroker || it->secretRef.has_value()) {
                result.diagnostics.push_back({
                    "ENVIRONMENT_MQTT_BINDING_INVALID",
                    "mqtt/huayan.mqtt/1 requires an explicit endpoint and no unresolved secretRef",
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
        result.bindingSet->bindings.push_back(std::move(resolved));
    }

    if (!result.diagnostics.empty()) {
        return result;
    }

    result.resolved = true;
    result.bindingSet->bindingSetId = set.bindingSetId;
    result.bindingSet->revision = set.revision;
    result.bindingSet->runtimeProfileId = set.runtimeProfileId;
    result.bindingSet->nonSecretDigest = computeNonSecretDigest(set);
    return result;
}

}  // namespace huayan::infrastructure::runtime
