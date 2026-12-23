#pragma once

#include "objectdraftediting.h"

#include <huayan/domain/engineering/CanonicalId.h>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QSet>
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

inline bool isDraftDefinition(const QJsonObject &d)
{
    if (!isUuid(d.value(QStringLiteral("id"))) ||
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
        if (!isUuid(r.value(QStringLiteral("id"))) || seen.contains(id) ||
            r.value(QStringLiteral("name")).toString().trimmed().isEmpty() ||
            !isUuid(type.value(QStringLiteral("id"))) ||
            !exactVersion(type.value(QStringLiteral("version"))) ||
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

inline bool resolvesDraftType(const QJsonArray &types, const QJsonObject &ref)
{
    int matches = 0;
    for (const auto &v : types) {
        if (!v.isObject()) return false;
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")) == ref.value(QStringLiteral("id")) &&
            candidate.value(QStringLiteral("version")) == ref.value(QStringLiteral("version"))) {
            eng::ObjectTypeDefinition resolved;
            if (!draft::parseObjectType(candidate, &resolved)) return false;
            ++matches;
        }
    }
    return matches == 1;
}

inline QJsonObject findExactDefinition(const QJsonArray &definitions,
                                       const QJsonObject &ref)
{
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
        if (!isUuid(a.value(QStringLiteral("id"))) ||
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

} // namespace huayan::designer::applicationdraft
