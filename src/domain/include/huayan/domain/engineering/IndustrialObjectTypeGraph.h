#pragma once

#include <huayan/domain/engineering/IndustrialObjectModel.h>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace huayan::domain::engineering {

// An exact definition version is the graph key, not its name or latest version.
using ObjectTypeKey = std::pair<std::string, std::string>;

inline ObjectTypeKey objectTypeKey(const ObjectTypeRef &ref)
{
    return {ref.id.value, ref.version};
}
inline ObjectTypeKey objectTypeKey(const ObjectTypeDefinition &type)
{
    return {type.id.value, type.version};
}

struct ObjectTypeGraphIssue {
    ObjectTypeKey type;
    std::string code;
    std::string elementId;
};

struct ObjectTypeGraphResolution {
    // Derived read-only effective projection, never a second stored definition.
    // Inherited members and roles retain IDs; owned part members never hoist.
    std::map<ObjectTypeKey, ObjectTypeDefinition> effective;
    std::vector<ObjectTypeGraphIssue> issues;
};

inline bool narrowsObjectConstraints(const ObjectMemberDefinition &child,
                                    const ObjectMemberDefinition &parent)
{
    if (!validObjectConstraints(child) || !validObjectConstraints(parent)) return false;
    const auto &c = child.constraints;
    const auto &p = parent.constraints;
    const auto type = parent.valueType;
    if (child.valueType != type) return false;
    // A finite enumeration can safely narrow any valid parent domain.
    if (!c.allowedValues.empty()) {
        return std::all_of(c.allowedValues.begin(), c.allowedValues.end(),
            [&](const auto &v) { return satisfiesObjectConstraints(v, parent); });
    }
    if (!p.allowedValues.empty()) return false;
    if (p.minimum && (!c.minimum || lessObjectNumber(*c.minimum, *p.minimum, type)))
        return false;
    if (p.maximum && (!c.maximum || lessObjectNumber(*p.maximum, *c.maximum, type)))
        return false;
    return true;
}

inline bool narrowsPartCardinality(const ObjectPartDeclaration &child,
                                  const ObjectPartDeclaration &parent)
{
    return child.minimum >= parent.minimum &&
        (!parent.maximum || (child.maximum && *child.maximum <= *parent.maximum));
}

// First design slice: one concrete specialization parent, explicit part role
// and cardinality, no cyclic owning graph. Controlled recursive declarations
// and instance construction are deliberately not admitted by this resolver.
inline ObjectTypeGraphResolution resolveObjectTypeGraph(
    const std::vector<ObjectTypeDefinition> &definitions)
{
    ObjectTypeGraphResolution result;
    std::map<ObjectTypeKey, const ObjectTypeDefinition*> indexed;
    auto report = [&](const ObjectTypeKey &type, std::string code, std::string element = {}) {
        result.issues.push_back({type, std::move(code), std::move(element)});
    };
    for (const auto &type : definitions) {
        const auto key = objectTypeKey(type);
        if (!indexed.emplace(key, &type).second) report(key, "duplicate-type-version");
        for (const auto &issue : validateObjectType(type))
            report(key, issue.code, issue.memberId);
    }
    if (!result.issues.empty()) return result;

    // Exact type substitution is either identical or an explicit transitive
    // specialization of the requested parent, not a same-name heuristic.
    const auto isSameOrDerived = [&](ObjectTypeRef candidate, const ObjectTypeRef &parent) {
        std::set<ObjectTypeKey> visited;
        const auto target = objectTypeKey(parent);
        while (true) {
            const auto key = objectTypeKey(candidate);
            if (key == target) return true;
            if (!visited.insert(key).second) return false;
            const auto it = indexed.find(key);
            if (it == indexed.end() || !it->second->baseTypeRef) return false;
            candidate = *it->second->baseTypeRef;
        }
    };

    enum class Visit { Resolving, Done, Failed };
    std::map<ObjectTypeKey, Visit> specialization;
    std::function<bool(const ObjectTypeKey &)> resolve = [&](const ObjectTypeKey &key) {
        const auto state = specialization.find(key);
        if (state != specialization.end()) {
            if (state->second == Visit::Resolving) report(key, "specialization-cycle");
            return state->second == Visit::Done;
        }
        const auto input = indexed.find(key);
        if (input == indexed.end()) return false;
        specialization[key] = Visit::Resolving;
        const auto &local = *input->second;
        ObjectTypeDefinition effective = local;
        if (local.baseTypeRef) {
            const auto baseKey = objectTypeKey(*local.baseTypeRef);
            if (!indexed.contains(baseKey)) {
                report(key, "missing-specialization-version");
                specialization[key] = Visit::Failed;
                return false;
            }
            if (!resolve(baseKey)) {
                specialization[key] = Visit::Failed;
                return false;
            }
            const auto &base = result.effective.at(baseKey);
            effective.members = base.members;
            effective.parts = base.parts;
            for (const auto &member : local.members) {
                auto inherited = std::find_if(effective.members.begin(), effective.members.end(),
                    [&](const auto &old) { return old.id.value == member.id.value; });
                if (inherited == effective.members.end()) {
                    effective.members.push_back(member);
                    continue;
                }
                // A stable identity may be renamed or given tighter value
                // constraints; its fundamental role/type/unit cannot change.
                if (member.category != inherited->category || member.valueType != inherited->valueType ||
                    member.unit != inherited->unit || member.configurable != inherited->configurable ||
                    member.required != inherited->required || !narrowsObjectConstraints(member,*inherited)) {
                    report(key, "inherited-member-semantics-changed", member.id.value);
                    continue;
                }
                auto replacement = member;
                // No implicit removal of an existing default. The author may
                // specify a different legal default when tightening a domain.
                if (!replacement.defaultValue) replacement.defaultValue = inherited->defaultValue;
                if (replacement.defaultValue && !satisfiesObjectConstraints(*replacement.defaultValue,replacement)) {
                    report(key, "inherited-default-out-of-constraints", member.id.value);
                    continue;
                }
                *inherited = std::move(replacement);
            }
            for (const auto &role : local.parts) {
                auto inherited = std::find_if(effective.parts.begin(), effective.parts.end(),
                    [&](const auto &old) { return old.id.value == role.id.value; });
                if (inherited == effective.parts.end()) {
                    effective.parts.push_back(role);
                    continue;
                }
                if (!narrowsPartCardinality(role,*inherited) ||
                    !isSameOrDerived(role.typeRef,inherited->typeRef)) {
                    report(key, "inherited-role-semantics-widened", role.id.value);
                    continue;
                }
                *inherited = role;
            }
        }
        std::set<std::string> names;
        std::set<std::string> elementIds;
        for (const auto &member : effective.members) {
            if (!names.insert(member.name).second) report(key,"duplicate-effective-member-name",member.id.value);
            if (!elementIds.insert(member.id.value).second) report(key,"duplicate-effective-element-id",member.id.value);
        }
        names.clear();
        for (const auto &role : effective.parts) {
            if (!names.insert(role.name).second) report(key,"duplicate-effective-role-name",role.id.value);
            if (!elementIds.insert(role.id.value).second) report(key,"duplicate-effective-element-id",role.id.value);
            if (!indexed.contains(objectTypeKey(role.typeRef))) report(key,"missing-part-type-version",role.id.value);
        }
        if (effective.kind == ObjectTypeKind::Atomic && !effective.parts.empty())
            report(key,"atomic-type-owns-parts");
        if (effective.kind == ObjectTypeKind::Composite && effective.parts.empty())
            report(key,"composite-type-requires-part");
        result.effective.emplace(key,std::move(effective));
        specialization[key] = Visit::Done;
        return true;
    };
    for (const auto &[key,_] : indexed) resolve(key);
    if (!result.issues.empty()) {
        result.effective.clear();
        return result;
    }

    // The same contributed element ID can occur in concrete versions of
    // its own lineage and in descendant overrides, but never as a new
    // unrelated declaration. Resolve its earliest declaring ancestor.
    std::map<std::string,std::pair<std::string,bool>> elementOwners;
    for (const auto &[key,type] : indexed) {
        auto checkOwner = [&](const std::string &id,bool part) {
            std::string origin = key.first;
            auto parent = type->baseTypeRef;
            while (parent) {
                const auto *ancestor = indexed.at(objectTypeKey(*parent));
                const bool declared = part
                    ? std::any_of(ancestor->parts.begin(),ancestor->parts.end(),[&](const auto &p){return p.id.value==id;})
                    : std::any_of(ancestor->members.begin(),ancestor->members.end(),[&](const auto &m){return m.id.value==id;});
                if (declared) origin = ancestor->id.value;
                parent = ancestor->baseTypeRef;
            }
            const auto identity = std::make_pair(origin,part);
            const auto [it,inserted] = elementOwners.emplace(id,identity);
            if (!inserted && it->second != identity) report(key,"unrelated-model-element-id",id);
        };
        for (const auto &m : type->members) checkOwner(m.id.value,false);
        for (const auto &p : type->parts) checkOwner(p.id.value,true);
    }
    if (!result.issues.empty()) {
        result.effective.clear();
        return result;
    }

    // Validate ownership on effective definitions, not merely local edges:
    // inherited parts can introduce a cycle even when each local graph was acyclic.
    std::map<ObjectTypeKey, Visit> ownership;
    std::function<void(const ObjectTypeKey &)> visit = [&](const ObjectTypeKey &key) {
        ownership[key] = Visit::Resolving;
        for (const auto &role : result.effective.at(key).parts) {
            const auto next = objectTypeKey(role.typeRef);
            const auto seen = ownership.find(next);
            if (seen != ownership.end() && seen->second == Visit::Resolving) {
                report(key,"part-ownership-cycle",role.id.value);
                continue;
            }
            if (seen == ownership.end()) visit(next);
        }
        ownership[key] = Visit::Done;
    };
    for (const auto &[key,_] : result.effective)
        if (!ownership.contains(key)) visit(key);
    if (!result.issues.empty()) result.effective.clear();
    return result;
}

} // namespace huayan::domain::engineering
