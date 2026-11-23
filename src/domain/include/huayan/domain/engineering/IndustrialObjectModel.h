#pragma once

#include <huayan/domain/engineering/CanonicalId.h>

#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace huayan::domain::engineering {

// Product model: industrial objects are not QML widgets, assets, protocol tags, or
// a separate DeviceType metamodel. This is the draft engineering representation.
enum class ObjectMemberCategory { Parameter, Configuration, Measurement };
enum class ObjectValueType { Number, Integer, Boolean, String };
using ObjectScalar = std::variant<double, std::int64_t, bool, std::string>;

struct ObjectMemberDefinition {
    CanonicalId id;
    std::string name;
    ObjectMemberCategory category{ObjectMemberCategory::Parameter};
    ObjectValueType valueType{ObjectValueType::Number};
    bool configurable{false};
    bool required{false};
    std::optional<ObjectScalar> defaultValue;
    std::string unit;
};

struct ObjectTypeDefinition {
    CanonicalId id;
    std::string version;  // concrete version, never "latest"
    std::string name;
    std::vector<ObjectMemberDefinition> members;
};

struct ObjectTypeRef {
    CanonicalId id;
    std::string version;
};

struct IndustrialObjectInstance {
    CanonicalId id;
    ObjectTypeRef typeRef;
    std::string name;
    // Only explicit, type-permitted configuration. Live values and data mappings
    // belong respectively to Runtime and IndustrialApplication/DataConnection.
    std::map<std::string, ObjectScalar> parameterValues;  // key = member CanonicalId
};

struct ObjectModelIssue {
    std::string code;
    std::string memberId;
};

[[nodiscard]] inline bool matchesObjectValueType(
    const ObjectScalar &value, ObjectValueType type) noexcept
{
    switch (type) {
    case ObjectValueType::Number:
        if (const auto *number = std::get_if<double>(&value))
            return std::isfinite(*number);
        return std::holds_alternative<std::int64_t>(value);
    case ObjectValueType::Integer: return std::holds_alternative<std::int64_t>(value);
    case ObjectValueType::Boolean: return std::holds_alternative<bool>(value);
    case ObjectValueType::String: return std::holds_alternative<std::string>(value);
    }
    return false;
}

[[nodiscard]] inline bool isExactObjectVersion(const std::string &version) noexcept
{
    if (version.empty()) return false;
    int dots = 0;
    bool segmentHasDigit = false;
    for (char c : version) {
        if (c == '.') {
            if (!segmentHasDigit || ++dots > 2) return false;
            segmentHasDigit = false;
        } else if (c >= '0' && c <= '9') {
            segmentHasDigit = true;
        } else {
            return false;
        }
    }
    return dots == 2 && segmentHasDigit;
}

[[nodiscard]] inline std::vector<ObjectModelIssue> validateObjectType(
    const ObjectTypeDefinition &type)
{
    std::vector<ObjectModelIssue> issues;
    if (!isCanonicalId(type.id.value)) issues.push_back({"invalid-type-id", {}});
    if (!isExactObjectVersion(type.version)) issues.push_back({"invalid-type-version", {}});
    if (type.name.empty()) issues.push_back({"type-name-required", {}});
    std::set<std::string> seen;
    for (const auto &member : type.members) {
        if (!isCanonicalId(member.id.value))
            issues.push_back({"invalid-member-id", member.id.value});
        if (!seen.insert(member.id.value).second)
            issues.push_back({"duplicate-member-id", member.id.value});
        if (member.name.empty())
            issues.push_back({"member-name-required", member.id.value});
        if (member.category == ObjectMemberCategory::Measurement && member.configurable)
            issues.push_back({"measurement-not-configurable", member.id.value});
        if (member.defaultValue && !matchesObjectValueType(*member.defaultValue, member.valueType))
            issues.push_back({"invalid-default-type", member.id.value});
    }
    return issues;
}

[[nodiscard]] inline std::vector<ObjectModelIssue> validateObjectInstance(
    const ObjectTypeDefinition &type, const IndustrialObjectInstance &instance)
{
    std::vector<ObjectModelIssue> issues = validateObjectType(type);
    if (!isCanonicalId(instance.id.value)) issues.push_back({"invalid-instance-id", {}});
    if (instance.name.empty()) issues.push_back({"instance-name-required", {}});
    if (instance.typeRef.id.value != type.id.value ||
        instance.typeRef.version != type.version)
        issues.push_back({"unresolved-definition-version", {}});
    std::map<std::string, const ObjectMemberDefinition *> members;
    for (const auto &m : type.members) members.emplace(m.id.value, &m);
    for (const auto &[memberId, value] : instance.parameterValues) {
        const auto it = members.find(memberId);
        if (it == members.end()) {
            issues.push_back({"unknown-member", memberId});
            continue;
        }
        const ObjectMemberDefinition &m = *it->second;
        if (!m.configurable || m.category == ObjectMemberCategory::Measurement)
            issues.push_back({"override-not-permitted", memberId});
        else if (!matchesObjectValueType(value, m.valueType))
            issues.push_back({"override-type-mismatch", memberId});
    }
    // Draft incompleteness is a diagnostic, never a fabricated default value.
    for (const auto &m : type.members) {
        if (m.required && m.configurable && !m.defaultValue &&
            instance.parameterValues.find(m.id.value) == instance.parameterValues.end())
            issues.push_back({"required-config-missing", m.id.value});
    }
    return issues;
}

}  // namespace huayan::domain::engineering
