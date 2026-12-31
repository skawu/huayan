#pragma once

#include "objectdraftediting.h"

#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/domain/engineering/EngineeringContent.h>

#include <utility>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QSet>
#include <QHash>
#include <QString>
#include <QVariantList>

#include <cmath>

namespace huayan::designer::applicationdraft {

namespace eng = huayan::domain::engineering;
namespace draft = huayan::designer::objectdraft;

inline bool isUuid(const QJsonValue &v)
{
    return v.isString() && eng::isCanonicalId(v.toString().toStdString());
}
inline bool exactVersion(const QJsonValue &v)
{
    return v.isString() && eng::isExactObjectVersion(v.toString().toStdString());
}

inline bool isExactTypeRef(const QJsonObject &ref)
{
    return ref.size() == 2 && isUuid(ref.value(QStringLiteral("id"))) &&
        exactVersion(ref.value(QStringLiteral("version")));
}

inline bool isDraftDefinition(const QJsonObject &d)
{
    if (d.size() != 5 || !isUuid(d.value(QStringLiteral("id"))) ||
        !exactVersion(d.value(QStringLiteral("version"))) ||
        d.value(QStringLiteral("name")).toString().trimmed().isEmpty() ||
        d.value(QStringLiteral("status")).toString() != QStringLiteral("draft") ||
        !d.value(QStringLiteral("roles")).isArray()) return false;

    const auto roles = d.value(QStringLiteral("roles")).toArray();
    if (roles.isEmpty()) return false;
    QSet<QString> seen;
    for (const auto &rv : roles) {
        if (!rv.isObject()) return false;
        const auto r = rv.toObject();
        const auto type = r.value(QStringLiteral("typeRef")).toObject();
        const auto id = r.value(QStringLiteral("id")).toString();
        if (r.size() != 5 || !isUuid(r.value(QStringLiteral("id"))) || seen.contains(id) ||
            r.value(QStringLiteral("name")).toString().trimmed().isEmpty() ||
            !isExactTypeRef(type) ||
            !r.value(QStringLiteral("min")).isDouble() ||
            !r.value(QStringLiteral("max")).isDouble()) return false;
        const double min = r.value(QStringLiteral("min")).toDouble();
        const double max = r.value(QStringLiteral("max")).toDouble();
        if (!std::isfinite(min) || !std::isfinite(max) || min < 0 || max < 1 ||
            min > max || min != std::floor(min) || max != std::floor(max) ||
            max > 100000) return false;
        seen.insert(id);
    }
    return true;
}

inline bool resolvesDraftType(const QJsonArray &types, const QJsonObject &ref,
                              eng::ObjectTypeDefinition *parsed = nullptr)
{
    if (!isExactTypeRef(ref)) return false;
    int matches = 0;
    for (const auto &v : types) {
        if (!v.isObject()) return false;
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")) == ref.value(QStringLiteral("id")) &&
            candidate.value(QStringLiteral("version")) == ref.value(QStringLiteral("version"))) {
            eng::ObjectTypeDefinition resolved;
            if (!draft::parseObjectType(candidate, &resolved)) return false;
            if (parsed) *parsed = std::move(resolved);
            ++matches;
        }
    }
    return matches == 1;
}

inline QJsonObject findExactDefinition(const QJsonArray &definitions,
                                       const QJsonObject &ref)
{
    if (!isExactTypeRef(ref)) return {};
    QJsonObject result;
    int matches = 0;
    for (const auto &v : definitions) {
        if (!v.isObject()) return {};
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")) == ref.value(QStringLiteral("id")) &&
            candidate.value(QStringLiteral("version")) == ref.value(QStringLiteral("version"))) {
            if (!isDraftDefinition(candidate)) return {};
            result = candidate;
            ++matches;
        }
    }
    return matches == 1 ? result : QJsonObject{};
}

inline QJsonObject findInstance(const QJsonArray &instances, const QString &instanceId)
{
    if (!isUuid(QJsonValue(instanceId))) return {};
    QJsonObject result;
    int matches = 0;
    for (const auto &v : instances) {
        if (!v.isObject()) return {};
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")).toString() == instanceId) {
            if (candidate.value(QStringLiteral("status")).toString() != QStringLiteral("draft"))
                return {};
            result = candidate;
            ++matches;
        }
    }
    return matches == 1 ? result : QJsonObject{};
}

inline bool uniqueRoleAssignments(const QJsonArray &assignments)
{
    QSet<QString> assignmentIds;
    QSet<QString> tuples;
    for (const auto &v : assignments) {
        if (!v.isObject()) return false;
        const auto a = v.toObject();
        if (a.size() != 3 || !isUuid(a.value(QStringLiteral("id"))) ||
            !isUuid(a.value(QStringLiteral("roleId"))) ||
            !isUuid(a.value(QStringLiteral("objectInstanceId")))) return false;
        const QString tuple = a.value(QStringLiteral("roleId")).toString() + QStringLiteral("@") +
                              a.value(QStringLiteral("objectInstanceId")).toString();
        const QString id = a.value(QStringLiteral("id")).toString();
        if (tuples.contains(tuple) || assignmentIds.contains(id)) return false;
        tuples.insert(tuple);
        assignmentIds.insert(id);
    }
    return true;
}


// A draft may be incomplete (below min), but it may never admit ambiguous,
// excessive or version-incompatible assignments. Identity is scoped by the
// selected application definition and instance, not by names or list indexes.
inline bool resolvesDraftDefinition(const QJsonObject &definition, const QJsonArray &types)
{
    if (!isDraftDefinition(definition)) return false;
    for (const auto &value : definition.value(QStringLiteral("roles")).toArray())
        if (!resolvesDraftType(types, value.toObject().value(QStringLiteral("typeRef")).toObject()))
            return false;
    return true;
}

inline bool isDraftApplicationInstance(const QJsonObject &app)
{
    const auto assigned = app.value(QStringLiteral("roleAssignments"));
    return app.size() == 5 && isUuid(app.value(QStringLiteral("id"))) &&
        !app.value(QStringLiteral("name")).toString().trimmed().isEmpty() &&
        app.value(QStringLiteral("status")).toString() == QStringLiteral("draft") &&
        isExactTypeRef(app.value(QStringLiteral("definitionRef")).toObject()) &&
        assigned.isArray() && uniqueRoleAssignments(assigned.toArray());
}

inline bool validApplicationAssignments(const QJsonObject &app, const QJsonObject &definition,
                                       const QJsonArray &types, const QJsonArray &objects)
{
    if (!isDraftApplicationInstance(app) || !resolvesDraftDefinition(definition, types))
        return false;
    const auto ref = app.value(QStringLiteral("definitionRef")).toObject();
    if (ref.value(QStringLiteral("id")) != definition.value(QStringLiteral("id")) ||
        ref.value(QStringLiteral("version")) != definition.value(QStringLiteral("version")))
        return false;
    QHash<QString, QJsonObject> roles;
    QHash<QString, int> counts;
    for (const auto &value : definition.value(QStringLiteral("roles")).toArray()) {
        const auto role = value.toObject();
        roles.insert(role.value(QStringLiteral("id")).toString(), role);
    }
    for (const auto &value : app.value(QStringLiteral("roleAssignments")).toArray()) {
        const auto assignment = value.toObject();
        const auto roleId = assignment.value(QStringLiteral("roleId")).toString();
        const auto role = roles.value(roleId);
        const auto object = findInstance(objects, assignment.value(QStringLiteral("objectInstanceId")).toString());
        if (role.isEmpty() || object.isEmpty() ||
            object.value(QStringLiteral("typeRef")).toObject() != role.value(QStringLiteral("typeRef")).toObject() ||
            ++counts[roleId] > role.value(QStringLiteral("max")).toInt())
            return false;
    }
    return true;
}

// Commit-time check on the assembled canonical candidate (after merging the
// authoritative on-disk subkeys). This is deliberately only the application
// identity/member graph, not Runtime readiness, data-source or presentation validation.
inline bool validApplicationGraph(const eng::EngineeringContent &content)
{
    QJsonObject definitions, objects, applications, data;
    if (!draft::parseSlot(content.definitions, &definitions) ||
        !draft::parseSlot(content.applications, &applications) ||
        !draft::parseSlot(content.data, &data)) return false;
    const auto rawDefs = definitions.value(QStringLiteral("applicationDefinitions"));
    const auto rawApps = applications.value(QStringLiteral("applicationInstances"));
    const auto rawConnections = data.value(QStringLiteral("objectMemberConnections"));
    if ((!rawDefs.isUndefined() && !rawDefs.isArray()) ||
        (!rawApps.isUndefined() && !rawApps.isArray()) ||
        (!rawConnections.isUndefined() && !rawConnections.isArray())) return false;
    const auto defs = rawDefs.toArray();
    const auto apps = rawApps.toArray();
    const auto connections = rawConnections.toArray();
    // Other domain owners' opaque siblings are not application facts. In an
    // object-only project there is no graph to resolve or validate.
    if (defs.isEmpty() && apps.isEmpty() && connections.isEmpty()) return true;
    if (!draft::parseSlot(content.objects, &objects)) return false;
    const auto types = definitions.value(QStringLiteral("objectTypes")).toArray();
    const auto instances = objects.value(QStringLiteral("instances")).toArray();
    for (const auto &value : defs) {
        const auto def = value.toObject();
        const QJsonObject ref{{QStringLiteral("id"), def.value(QStringLiteral("id"))},
                              {QStringLiteral("version"), def.value(QStringLiteral("version"))}};
        if (findExactDefinition(defs, ref).isEmpty() || !resolvesDraftDefinition(def, types)) return false;
    }
    QSet<QString> appIds;
    for (const auto &value : apps) {
        const auto app = value.toObject();
        const auto id = app.value(QStringLiteral("id")).toString();
        if (appIds.contains(id) ||
            !validApplicationAssignments(app, findExactDefinition(defs, app.value(QStringLiteral("definitionRef")).toObject()),
                                         types, instances)) return false;
        appIds.insert(id);
    }
    QSet<QString> connectionIds;
    QSet<QString> targets;
    for (const auto &value : connections) {
        const auto connection = value.toObject();
        const auto id = connection.value(QStringLiteral("id")).toString();
        const auto appId = connection.value(QStringLiteral("applicationInstanceId")).toString();
        const auto assignmentId = connection.value(QStringLiteral("roleAssignmentId")).toString();
        const auto target = connection.value(QStringLiteral("target")).toObject();
        const auto objectId = target.value(QStringLiteral("objectInstanceId")).toString();
        const auto memberId = target.value(QStringLiteral("memberId")).toString();
        const auto targetKey = appId + QLatin1Char('/') + objectId + QLatin1Char('/') + memberId;
        if (!isUuid(QJsonValue(id)) || !isUuid(QJsonValue(assignmentId)) ||
            !isUuid(QJsonValue(memberId)) || connectionIds.contains(id) || targets.contains(targetKey))
            return false;
        const auto app = findInstance(apps, appId);
        const auto object = findInstance(instances, objectId);
        if (app.isEmpty() || object.isEmpty()) return false;
        bool assigned = false;
        for (const auto &v : app.value(QStringLiteral("roleAssignments")).toArray()) {
            const auto assignment = v.toObject();
            if (assignment.value(QStringLiteral("id")).toString() == assignmentId &&
                assignment.value(QStringLiteral("objectInstanceId")).toString() == objectId)
                assigned = true;
        }
        eng::ObjectTypeDefinition type;
        const auto typeRef = object.value(QStringLiteral("typeRef")).toObject();
        if (!assigned || target.value(QStringLiteral("typeVersion")) != typeRef.value(QStringLiteral("version")) ||
            !resolvesDraftType(types, typeRef, &type)) return false;
        bool memberFound = false;
        for (const auto &member : type.members) {
            if (member.id.value == memberId.toStdString() &&
                member.category == eng::ObjectMemberCategory::Measurement) memberFound = true;
        }
        if (!memberFound) return false;
        connectionIds.insert(id);
        targets.insert(targetKey);
    }
    return true;
}

} // namespace huayan::designer::applicationdraft
