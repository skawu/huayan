#include "EnvironmentBindingResolver.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <tuple>

#include <rapidjson/document.h>

namespace huayan::infrastructure::runtime {
namespace {

constexpr std::uintmax_t kMaxBindingSetBytes = 1024 * 1024;
constexpr std::size_t kMaxBindings = 256;

void reject(EnvironmentBindingResolutionResult& result,
            std::string code,
            std::string message,
            std::string requirementKey = {})
{
    result.diagnostics.push_back(
        {std::move(code), std::move(message), std::move(requirementKey)});
}

std::optional<std::string> memberString(
    const rapidjson::Value& object, const char* name)
{
    const auto it = object.FindMember(name);
    if (it == object.MemberEnd() || !it->value.IsString()) return std::nullopt;
    return std::string(it->value.GetString(), it->value.GetStringLength());
}

std::optional<std::uint64_t> memberUint64(
    const rapidjson::Value& object, const char* name)
{
    const auto it = object.FindMember(name);
    if (it == object.MemberEnd() || !it->value.IsUint64()) return std::nullopt;
    return it->value.GetUint64();
}

std::optional<bool> memberBool(const rapidjson::Value& object, const char* name)
{
    const auto it = object.FindMember(name);
    if (it == object.MemberEnd() || !it->value.IsBool()) return std::nullopt;
    return it->value.GetBool();
}

const rapidjson::Value* memberObject(
    const rapidjson::Value& object, const char* name)
{
    const auto it = object.FindMember(name);
    return it != object.MemberEnd() && it->value.IsObject() ? &it->value : nullptr;
}

const rapidjson::Value* memberArray(
    const rapidjson::Value& object, const char* name)
{
    const auto it = object.FindMember(name);
    return it != object.MemberEnd() && it->value.IsArray() ? &it->value : nullptr;
}

bool isRequirementKey(std::string_view value)
{
    return !value.empty()
        && std::all_of(value.begin(), value.end(), [](unsigned char c) {
               return std::isalnum(c) || c == '.' || c == '_' || c == '-';
           });
}

std::optional<std::string> scalarString(const rapidjson::Value& value)
{
    if (value.IsString()) {
        return std::string(value.GetString(), value.GetStringLength());
    }
    if (value.IsBool()) return value.GetBool() ? "true" : "false";
    if (value.IsInt64()) return std::to_string(value.GetInt64());
    if (value.IsUint64()) return std::to_string(value.GetUint64());
    if (value.IsDouble()) {
        std::ostringstream out;
        out.precision(17);
        out << value.GetDouble();
        return out.str();
    }
    return std::nullopt;
}

std::optional<std::string> readBounded(const std::filesystem::path& path)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec
        || std::filesystem::is_symlink(path, ec) || ec) {
        return std::nullopt;
    }
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || size > kMaxBindingSetBytes) return std::nullopt;
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(in), {});
}

bool parsePort(std::string_view value)
{
    if (value.empty()) return false;
    unsigned port = 0;
    const auto* begin = value.data();
    const auto* end = value.data() + value.size();
    const auto result = std::from_chars(begin, end, port);
    return result.ec == std::errc{} && result.ptr == end
        && port >= 1 && port <= 65535;
}

bool validMqttEndpoint(std::string_view endpoint)
{
    constexpr std::string_view tcp = "tcp://";
    constexpr std::string_view mqtt = "mqtt://";
    std::string_view rest;
    if (endpoint.starts_with(tcp)) rest = endpoint.substr(tcp.size());
    else if (endpoint.starts_with(mqtt)) rest = endpoint.substr(mqtt.size());
    else return false;

    if (rest.empty() || rest.find('@') != std::string_view::npos
        || rest.find('/') != std::string_view::npos
        || rest.find('?') != std::string_view::npos
        || rest.find('#') != std::string_view::npos) {
        return false;
    }

    if (rest.front() == '[') {
        const auto close = rest.find(']');
        if (close == std::string_view::npos || close == 1
            || close + 2 > rest.size() || rest[close + 1] != ':') {
            return false;
        }
        return parsePort(rest.substr(close + 2));
    }

    const auto colon = rest.rfind(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 >= rest.size()) {
        return false;
    }
    return parsePort(rest.substr(colon + 1));
}

bool parseBindingSet(const std::string& bytes,
                     EnvironmentBindingSet& out,
                     EnvironmentBindingResolutionResult& result)
{
    rapidjson::Document doc;
    doc.Parse(bytes.data(), bytes.size());
    if (doc.HasParseError() || !doc.IsObject() || doc.MemberCount() != 6) {
        reject(result, "ENVIRONMENT_BINDING_SET_INVALID",
               "binding set JSON does not match v1 root shape");
        return false;
    }

    const auto contract = memberString(doc, "contract");
    const auto bindingSetId = memberString(doc, "bindingSetId");
    const auto revision = memberUint64(doc, "revision");
    const auto runtimeProfileId = memberString(doc, "runtimeProfileId");
    const auto updatedAt = memberString(doc, "updatedAt");
    const auto* bindings = memberArray(doc, "bindings");
    if (!contract || *contract != "huayan.environment-binding-set/1"
        || !bindingSetId || bindingSetId->empty()
        || !revision || *revision == 0
        || !runtimeProfileId || runtimeProfileId->empty()
        || !updatedAt || updatedAt->empty()
        || !bindings || bindings->Size() > kMaxBindings) {
        reject(result, "ENVIRONMENT_BINDING_SET_INVALID",
               "binding set identity or contract is invalid");
        return false;
    }

    EnvironmentBindingSet parsed;
    parsed.bindingSetId = *bindingSetId;
    parsed.revision = *revision;
    parsed.runtimeProfileId = *runtimeProfileId;
    parsed.updatedAt = *updatedAt;

    std::set<std::string> keys;
    for (const auto& value : bindings->GetArray()) {
        if (!value.IsObject()
            || (value.MemberCount() != 4 && value.MemberCount() != 5)) {
            reject(result, "ENVIRONMENT_BINDING_SET_INVALID",
                   "binding shape is invalid");
            return false;
        }
        const auto key = memberString(value, "requirementKey");
        const auto kind = memberString(value, "kind");
        const auto enabled = memberBool(value, "enabled");
        const auto* values = memberObject(value, "nonSecretValues");
        const auto secretRef = memberString(value, "secretRef");
        if (!key || !isRequirementKey(*key) || !keys.insert(*key).second
            || !kind || kind->empty() || !enabled || !values) {
            reject(result, "ENVIRONMENT_BINDING_SET_INVALID",
                   "binding identity/kind/enabled/nonSecretValues is invalid",
                   key.value_or(std::string{}));
            return false;
        }

        EnvironmentBinding binding;
        binding.requirementKey = *key;
        binding.kind = *kind;
        binding.enabled = *enabled;
        binding.secretRef = secretRef;
        for (auto it = values->MemberBegin(); it != values->MemberEnd(); ++it) {
            const auto scalar = scalarString(it->value);
            if (!scalar) {
                reject(result, "ENVIRONMENT_BINDING_SET_INVALID",
                       "nonSecretValues may only contain scalar values", *key);
                return false;
            }
            binding.nonSecretValues.emplace(
                std::string(it->name.GetString(), it->name.GetStringLength()), *scalar);
        }
        parsed.bindings.push_back(std::move(binding));
    }

    out = std::move(parsed);
    return true;
}

bool validateBindingForRequirement(
    const RuntimeEnvironmentRequirement& requirement,
    const EnvironmentBinding& binding,
    EnvironmentBindingResolutionResult& result)
{
    if (!binding.enabled) {
        reject(result, "ENVIRONMENT_BINDING_DISABLED",
               "required environment binding is disabled", requirement.requirementKey);
        return false;
    }
    if (binding.kind != requirement.kind) {
        reject(result, "ENVIRONMENT_BINDING_KIND_MISMATCH",
               "environment binding kind does not match package requirement",
               requirement.requirementKey);
        return false;
    }

    if (requirement.kind == "mqtt" && requirement.contract == "huayan.mqtt/1") {
        if (binding.secretRef) {
            reject(result, "ENVIRONMENT_SECRET_PROVIDER_UNAVAILABLE",
                   "V0.1 Local Runtime has no approved secret provider for this binding",
                   requirement.requirementKey);
            return false;
        }
        const auto endpoint = binding.nonSecretValues.find("endpoint");
        if (endpoint == binding.nonSecretValues.end() || !validMqttEndpoint(endpoint->second)) {
            reject(result, "ENVIRONMENT_BINDING_INVALID",
                   "MQTT binding requires an explicit tcp://host:port or mqtt://host:port endpoint",
                   requirement.requirementKey);
            return false;
        }
        return true;
    }

    reject(result, "ENVIRONMENT_REQUIREMENT_UNSUPPORTED",
           "Runtime does not support the required environment contract",
           requirement.requirementKey);
    return false;
}

} // namespace

bool EnvironmentBindingResolver::acceptsMqttEndpoint(std::string_view endpoint)
{
    return validMqttEndpoint(endpoint);
}

std::string EnvironmentBindingResolver::nonSecretDigest(
    const EnvironmentBindingSet& bindingSet)
{
    std::ostringstream out;
    out << "huayan.environment-binding-set-integrity/1\n";
    out << "binding-set\t" << bindingSet.bindingSetId << '\t'
        << bindingSet.revision << '\t' << bindingSet.runtimeProfileId << '\n';

    auto bindings = bindingSet.bindings;
    std::sort(bindings.begin(), bindings.end(), [](const auto& a, const auto& b) {
        return std::tie(a.requirementKey, a.kind)
             < std::tie(b.requirementKey, b.kind);
    });
    for (const auto& binding : bindings) {
        out << "binding\t" << binding.requirementKey << '\t' << binding.kind
            << '\t' << (binding.enabled ? "enabled" : "disabled") << '\n';
        for (const auto& [key, value] : binding.nonSecretValues) {
            out << "value\t" << binding.requirementKey << '\t'
                << key << '\t' << value << '\n';
        }
        if (binding.secretRef) {
            out << "secret-ref-present\t" << binding.requirementKey << '\n';
        }
    }
    return RuntimePackageAdmission::sha256Hex(out.str());
}

EnvironmentBindingResolutionResult EnvironmentBindingResolver::resolveFile(
    const std::vector<RuntimeEnvironmentRequirement>& requirements,
    const std::filesystem::path& bindingSetPath,
    const std::string& expectedRuntimeProfileId) const
{
    EnvironmentBindingResolutionResult result;
    if (requirements.empty()) {
        ResolvedEnvironmentBindingSet empty;
        empty.runtimeProfileId = expectedRuntimeProfileId;
        result.resolved = true;
        result.bindingSet = std::move(empty);
        return result;
    }

    const auto bytes = readBounded(bindingSetPath);
    if (!bytes) {
        reject(result, "ENVIRONMENT_BINDING_SET_MISSING",
               "required EnvironmentBindingSet is missing or unreadable");
        return result;
    }

    EnvironmentBindingSet bindingSet;
    if (!parseBindingSet(*bytes, bindingSet, result)) return result;
    if (expectedRuntimeProfileId.empty()
        || bindingSet.runtimeProfileId != expectedRuntimeProfileId) {
        reject(result, "ENVIRONMENT_PROFILE_MISMATCH",
               "binding set runtimeProfileId does not match selected Runtime profile");
        return result;
    }

    ResolvedEnvironmentBindingSet resolved;
    resolved.bindingSetId = bindingSet.bindingSetId;
    resolved.revision = bindingSet.revision;
    resolved.runtimeProfileId = bindingSet.runtimeProfileId;
    resolved.nonSecretDigest = nonSecretDigest(bindingSet);

    for (const auto& requirement : requirements) {
        const auto it = std::find_if(
            bindingSet.bindings.begin(), bindingSet.bindings.end(),
            [&](const auto& binding) {
                return binding.requirementKey == requirement.requirementKey;
            });
        if (it == bindingSet.bindings.end()) {
            reject(result, "ENVIRONMENT_BINDING_MISSING",
                   "required environment binding is absent",
                   requirement.requirementKey);
            return result;
        }
        if (!validateBindingForRequirement(requirement, *it, result)) return result;
        resolved.bindings.push_back({requirement, *it});
    }

    result.resolved = true;
    result.bindingSet = std::move(resolved);
    return result;
}

} // namespace huayan::infrastructure::runtime
