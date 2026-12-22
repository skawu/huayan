#pragma once
#include <huayan/domain/engineering/IndustrialObjectTypeGraph.h>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace huayan::domain::engineering {

struct ObjectInstanceGraphIssue {
    std::string code;
    std::string instanceId;
    std::string elementId;
};

struct ObjectInstanceGraphValidation {
    std::vector<ObjectInstanceGraphIssue> issues;
    std::vector<ObjectInstanceGraphIssue> draftWarnings;
};

inline bool matchesPartType(const ObjectTypeGraphResolution &types,
                            ObjectTypeRef concrete, const ObjectTypeRef &required)
{
    std::set<ObjectTypeKey> visited;
    const auto target = objectTypeKey(required);
    while (true) {
        const auto key = objectTypeKey(concrete);
        if (key == target) return types.effective.contains(key);
        if (!visited.insert(key).second) return false;
        const auto type = types.effective.find(key);
        if (type == types.effective.end() || !type->second.baseTypeRef) return false;
        concrete = *type->second.baseTypeRef;
    }
}

// Project ownership is a finite forest. Each instance is one complete object
// with a stable identity, exact type version and at most one owning role.
inline ObjectInstanceGraphValidation validateObjectInstanceGraph(
    const ObjectTypeGraphResolution &types,
    const std::vector<IndustrialObjectInstance> &instances)
{
    ObjectInstanceGraphValidation result;
    if (!types.issues.empty()) {
        result.issues.push_back({"unresolved-type-graph", {}, {}});
        return result;
    }
    std::map<std::string,const IndustrialObjectInstance*> indexed;
    auto issue=[&](std::string code,const IndustrialObjectInstance &i,std::string element={}) {
        result.issues.push_back({std::move(code),i.id.value,std::move(element)});
    };
    for (const auto &object : instances) {
        if (!indexed.emplace(object.id.value,&object).second)
            issue("duplicate-instance-id",object);
        const auto type=types.effective.find(objectTypeKey(object.typeRef));
        if (type == types.effective.end()) {
            issue("unresolved-definition-version",object);
            continue;
        }
        for (const auto &i : validateObjectInstance(type->second,object)) {
            if (i.code == "required-config-missing")
                result.draftWarnings.push_back({i.code,object.id.value,i.memberId});
            else issue(i.code,object,i.memberId);
        }
    }
    if (!result.issues.empty()) return result;
    using RoleKey=std::pair<std::string,std::string>;
    std::map<RoleKey,std::size_t> roleCounts;
    for (const auto &object : instances) {
        if (!object.owner) continue;
        const auto &owner=*object.owner;
        if (!isCanonicalId(owner.parentId.value) || !isCanonicalId(owner.partRoleId.value) ||
            owner.parentId.value == object.id.value) {
            issue("invalid-part-owner",object,owner.partRoleId.value);
            continue;
        }
        const auto parent=indexed.find(owner.parentId.value);
        if (parent == indexed.end()) {
            issue("missing-part-parent",object,owner.partRoleId.value);
            continue;
        }
        const auto &parentType=types.effective.at(objectTypeKey(parent->second->typeRef));
        const auto role=std::find_if(parentType.parts.begin(),parentType.parts.end(),
            [&](const auto &p){return p.id.value==owner.partRoleId.value;});
        if (role == parentType.parts.end()) {
            issue("unknown-owning-role",object,owner.partRoleId.value);
            continue;
        }
        if (!matchesPartType(types,object.typeRef,role->typeRef)) {
            issue("part-instance-type-mismatch",object,owner.partRoleId.value);
            continue;
        }
        ++roleCounts[{owner.parentId.value,owner.partRoleId.value}];
    }
    for (const auto &object:instances) {
        const auto &type=types.effective.at(objectTypeKey(object.typeRef));
        for (const auto &role:type.parts) {
            const auto count=roleCounts[{object.id.value,role.id.value}];
            if (count<role.minimum || (role.maximum && count>*role.maximum))
                issue("part-instance-cardinality",object,role.id.value);
        }
    }
    // Defend against forged ownership cycles independently of type validation.
    for (const auto &object:instances) {
        std::set<std::string> ancestors{object.id.value};
        const auto *cursor=&object;
        while (cursor->owner) {
            const auto parent=indexed.find(cursor->owner->parentId.value);
            if (parent == indexed.end()) break;
            if (!ancestors.insert(parent->first).second) {
                issue("instance-ownership-cycle",object,cursor->owner->partRoleId.value);
                break;
            }
            cursor=parent->second;
        }
    }
    return result;
}

struct ObjectInstanceCreation {
    std::vector<IndustrialObjectInstance> instances;
    ObjectInstanceGraphValidation validation;
};

// Stage an entire independent subtree, never mutate a project or materialize
// a shared reference. Explicit root counts select variation; nested required
// parts use their declared minimum. The transaction budget protects authoring
// resources independently of a declared (possibly open) role cardinality.
inline ObjectInstanceCreation prepareObjectInstanceTree(
    const ObjectTypeGraphResolution &types,const ObjectTypeRef &rootType,
    const std::string &name,const std::map<std::string,ObjectScalar> &configuration,
    const std::map<std::string,std::uint32_t> &rootRoleCounts={},
    std::size_t transactionBudget=10000)
{
    ObjectInstanceCreation result;
    auto fail=[&](std::string code,std::string id={},std::string element={}) {
        result.validation.issues.push_back({std::move(code),std::move(id),std::move(element)});
    };
    if (!types.issues.empty() || !types.effective.contains(objectTypeKey(rootType))) {
        fail("unresolved-definition-version"); return result;
    }
    const auto &root=types.effective.at(objectTypeKey(rootType));
    for (const auto &[roleId,_]:rootRoleCounts) {
        if (std::none_of(root.parts.begin(),root.parts.end(),[&](const auto &p){return p.id.value==roleId;}))
            fail("unknown-part-count-role",{},roleId);
    }
    if (!result.validation.issues.empty()) return result;

    std::function<bool(const ObjectTypeRef&,const std::string&,std::optional<ObjectPartOwner>,bool)> add;
    add=[&](const ObjectTypeRef &ref,const std::string &label,std::optional<ObjectPartOwner> owner,bool isRoot) {
        if (result.instances.size()>=transactionBudget) {
            fail("instance-transaction-budget-exceeded");
            return false;
        }
        const auto type=types.effective.find(objectTypeKey(ref));
        if (type==types.effective.end()) {fail("unresolved-definition-version");return false;}
        IndustrialObjectInstance object;
        object.id=generateCanonicalId();
        object.typeRef=ref;
        object.name=label;
        object.owner=owner;
        if (isRoot) object.parameterValues=configuration; // children never copy parent parameters
        for (const auto &i:validateObjectInstance(type->second,object)) {
            if (i.code!="required-config-missing") fail(i.code,object.id.value,i.memberId);
        }
        if (!result.validation.issues.empty()) return false;
        const auto parentId=object.id;
        result.instances.push_back(std::move(object));
        for (const auto &role:type->second.parts) {
            std::uint32_t count=role.minimum;
            if (isRoot) {
                const auto choice=rootRoleCounts.find(role.id.value);
                if (choice!=rootRoleCounts.end()) count=choice->second;
            }
            if (count<role.minimum || (role.maximum && count>*role.maximum)) {
                fail("part-instance-cardinality",parentId.value,role.id.value);
                return false;
            }
            if (count>transactionBudget-result.instances.size()) {
                fail("instance-transaction-budget-exceeded",parentId.value,role.id.value);
                return false;
            }
            for (std::uint32_t n=0;n<count;++n) {
                // Display order/name aids navigation, never serves as identity.
                const std::string display=label+" / "+role.name+" "+std::to_string(static_cast<std::uint64_t>(n)+1);
                if (!add(role.typeRef,display,ObjectPartOwner{parentId,role.id},false)) return false;
            }
        }
        return true;
    };
    if (!add(rootType,name,std::nullopt,true)) {
        result.instances.clear(); return result;
    }
    result.validation=validateObjectInstanceGraph(types,result.instances);
    if (!result.validation.issues.empty()) result.instances.clear();
    return result;
}

} // namespace huayan::domain::engineering
