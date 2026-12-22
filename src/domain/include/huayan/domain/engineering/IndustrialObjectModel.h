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

// Inclusive bounds apply only to numeric/integer members. Values use the
// declared scalar type; an empty allowedValues list means no enumeration limit.
struct ObjectValueConstraints {
    std::optional<ObjectScalar> minimum;
    std::optional<ObjectScalar> maximum;
    std::vector<ObjectScalar> allowedValues;
};

struct ObjectMemberDefinition {
    CanonicalId id;
    std::string name;
    ObjectMemberCategory category{ObjectMemberCategory::Parameter};
    ObjectValueType valueType{ObjectValueType::Number};
    bool configurable{false};
    bool required{false};
    std::optional<ObjectScalar> defaultValue;
    std::string unit;
    ObjectValueConstraints constraints;
};

struct ObjectTypeRef {
    CanonicalId id;
    std::string version;
};

enum class ObjectTypeKind { Atomic, Composite };

// A declaration owns a role, not the referenced definition or an instance.
// The optional maximum is an explicit open upper bound, never a magic number.
// Concrete part instances and ownership links are created in the instance slice.
struct ObjectPartDeclaration {
    CanonicalId id;
    std::string name;
    ObjectTypeRef typeRef;
    std::uint32_t minimum{1};
    std::optional<std::uint32_t> maximum{1};
};

struct ObjectTypeDefinition {
    CanonicalId id;
    std::string version;  // concrete version, never "latest"
    std::string name;
    std::vector<ObjectMemberDefinition> members;
    ObjectTypeKind kind{ObjectTypeKind::Atomic};
    std::vector<ObjectPartDeclaration> parts{};
    std::optional<ObjectTypeRef> baseTypeRef{};
};

struct ObjectPartOwner {
    CanonicalId parentId;
    CanonicalId partRoleId;
};

struct IndustrialObjectInstance {
    CanonicalId id;
    ObjectTypeRef typeRef;
    std::string name;
    // Only explicit, type-permitted configuration. Live values and data mappings
    // belong respectively to Runtime and IndustrialApplication/DataConnection.
    std::map<std::string, ObjectScalar> parameterValues;  // key = member CanonicalId
    // Stored on the child only: the unique owning parent and role, not a
    // copied nested instance or an identity derived from its array position.
    std::optional<ObjectPartOwner> owner{};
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

[[nodiscard]] inline bool lessObjectNumber(
    const ObjectScalar &a, const ObjectScalar &b, ObjectValueType type) noexcept
{
    // Callers validate scalar types first; integer comparisons remain exact.
    if (type == ObjectValueType::Integer)
        return std::get<std::int64_t>(a) < std::get<std::int64_t>(b);
    const auto number = [](const ObjectScalar &v) {
        if (const auto *n = std::get_if<double>(&v)) return *n;
        return static_cast<double>(std::get<std::int64_t>(v));
    };
    return number(a) < number(b);
}

[[nodiscard]] inline bool sameObjectValue(
    const ObjectScalar &a, const ObjectScalar &b, ObjectValueType type) noexcept
{
    if (!matchesObjectValueType(a, type) || !matchesObjectValueType(b, type)) return false;
    if (type == ObjectValueType::Number || type == ObjectValueType::Integer)
        return !lessObjectNumber(a, b, type) && !lessObjectNumber(b, a, type);
    return a == b;
}

[[nodiscard]] inline bool validObjectConstraints(const ObjectMemberDefinition &member) noexcept
{
    const auto type = member.valueType;
    const auto &c = member.constraints;
    const bool numeric = type == ObjectValueType::Number || type == ObjectValueType::Integer;
    if ((c.minimum || c.maximum) && !numeric) return false;
    if (c.minimum && !matchesObjectValueType(*c.minimum, type)) return false;
    if (c.maximum && !matchesObjectValueType(*c.maximum, type)) return false;
    if (c.minimum && c.maximum && lessObjectNumber(*c.maximum, *c.minimum, type))
        return false;
    for (std::size_t i = 0; i < c.allowedValues.size(); ++i) {
        const auto &v = c.allowedValues[i];
        if (!matchesObjectValueType(v, type)) return false;
        if (c.minimum && lessObjectNumber(v, *c.minimum, type)) return false;
        if (c.maximum && lessObjectNumber(*c.maximum, v, type)) return false;
        for (std::size_t j = 0; j < i; ++j)
            if (sameObjectValue(c.allowedValues[j], v, type)) return false;
    }
    return true;
}

[[nodiscard]] inline bool satisfiesObjectConstraints(
    const ObjectScalar &value, const ObjectMemberDefinition &member) noexcept
{
    if (!matchesObjectValueType(value, member.valueType) || !validObjectConstraints(member))
        return false;
    const auto &c = member.constraints;
    if (c.minimum && lessObjectNumber(value, *c.minimum, member.valueType)) return false;
    if (c.maximum && lessObjectNumber(*c.maximum, value, member.valueType)) return false;
    if (c.allowedValues.empty()) return true;
    for (const auto &allowed : c.allowedValues)
        if (sameObjectValue(allowed, value, member.valueType)) return true;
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
        if (!validObjectConstraints(member))
            issues.push_back({"invalid-member-constraints", member.id.value});
        if (member.defaultValue && !matchesObjectValueType(*member.defaultValue, member.valueType))
            issues.push_back({"invalid-default-type", member.id.value});
        else if (member.defaultValue && validObjectConstraints(member) &&
                 !satisfiesObjectConstraints(*member.defaultValue, member))
            issues.push_back({"default-out-of-constraints", member.id.value});
    }
    if (type.baseTypeRef &&
        (!isCanonicalId(type.baseTypeRef->id.value) ||
         !isExactObjectVersion(type.baseTypeRef->version) ||
         type.baseTypeRef->id.value == type.id.value))
        issues.push_back({"invalid-specialization-reference", {}});
    if (type.kind == ObjectTypeKind::Atomic && !type.parts.empty())
        issues.push_back({"atomic-type-owns-parts", {}});
    std::set<std::string> roleNames;
    for (const auto &part : type.parts) {
        if (!isCanonicalId(part.id.value))
            issues.push_back({"invalid-part-role-id", part.id.value});
        if (!seen.insert(part.id.value).second)
            issues.push_back({"duplicate-model-element-id", part.id.value});
        if (part.name.empty() || !roleNames.insert(part.name).second)
            issues.push_back({"invalid-or-duplicate-part-role-name", part.id.value});
        if (!isCanonicalId(part.typeRef.id.value) ||
            !isExactObjectVersion(part.typeRef.version) ||
            part.typeRef.id.value == type.id.value)
            issues.push_back({"invalid-part-type-reference", part.id.value});
        if (part.maximum && *part.maximum < part.minimum)
            issues.push_back({"invalid-part-cardinality", part.id.value});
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
        else if (!satisfiesObjectConstraints(value, m))
            issues.push_back({"override-out-of-constraints", memberId});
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
