#pragma once

#include <huayan/domain/engineering/IndustrialObjectInstanceGraph.h>

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QVariantMap>
#include <QString>

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>

namespace huayan::designer::objectdraft {

// Opaque canonical slots have multiple domain owners; edit only an explicitly
// owned subkey. Missing slots are empty objects, malformed slots fail closed.
inline bool parseSlot(const std::string &raw, QJsonObject *out)
{
    if (!out) return false;
    if (raw.empty()) { *out = QJsonObject(); return true; }
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(QByteArray::fromStdString(raw), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return false;
    *out = document.object();
    return true;
}

inline bool sessionSlot(const QVariantMap &document, const QString &name, QJsonObject *out)
{
    const QVariantMap content = document.value(QStringLiteral("canonicalContent")).toMap();
    const QVariant slot = content.value(name);
    if (!slot.isValid() || slot.isNull()) return parseSlot({}, out);
    if (slot.metaType().id() != QMetaType::QString) return false;
    return parseSlot(slot.toString().toStdString(), out);
}

inline void setSessionSlot(QVariantMap *document, const QString &name,
                           const QJsonObject &value)
{
    QVariantMap content = document->value(QStringLiteral("canonicalContent")).toMap();
    content.insert(name, QString::fromUtf8(QJsonDocument(value).toJson(QJsonDocument::Compact)));
    document->insert(QStringLiteral("canonicalContent"), content);
}

inline QByteArray subkeySignature(const QJsonObject &slot, const QString &key)
{
    QJsonObject envelope;
    envelope.insert(QStringLiteral("subkey"), slot.value(key));
    return QJsonDocument(envelope).toJson(QJsonDocument::Compact);
}

// Guard against a stale editing session overwriting newer on-disk subkey edits.
// Other sibling keys are always kept from the actual on-disk canonical document.
inline bool mergeEditedSubkey(std::string *canonicalSlot, const QVariantMap &document,
                              const QString &slotName, const QString &subkey,
                              const QByteArray &original, QString *error)
{
    QJsonObject disk;
    QJsonObject edited;
    if (!canonicalSlot || !parseSlot(*canonicalSlot, &disk) ||
        !sessionSlot(document, slotName, &edited)) {
        if (error) *error = QStringLiteral("INVALID_CANONICAL_OBJECT_SLOT");
        return false;
    }
    if (subkeySignature(disk, subkey) != original) {
        if (error) *error = QStringLiteral("OBJECT_MODEL_CONCURRENT_CHANGE");
        return false;
    }
    const QJsonValue replacement = edited.value(subkey);
    if (!replacement.isArray()) {
        if (error) *error = QStringLiteral("OBJECT_MODEL_ARRAY_REQUIRED");
        return false;
    }
    disk.insert(subkey, replacement);
    *canonicalSlot = QJsonDocument(disk).toJson(QJsonDocument::Compact).toStdString();
    return true;
}

inline std::optional<domain::engineering::ObjectScalar> readScalar(
    const QJsonValue &value, domain::engineering::ObjectValueType type)
{
    using namespace domain::engineering;
    if (type == ObjectValueType::Boolean && value.isBool()) return ObjectScalar{value.toBool()};
    if (type == ObjectValueType::String && value.isString())
        return ObjectScalar{value.toString().toStdString()};
    if (type == ObjectValueType::Integer && value.isDouble()) {
        const double n = value.toDouble();
        if (std::isfinite(n) && std::floor(n) == n &&
            n >= -9007199254740991.0 && n <= 9007199254740991.0)
            return ObjectScalar{static_cast<std::int64_t>(n)};
    }
    if (type == ObjectValueType::Number && value.isDouble() &&
        std::isfinite(value.toDouble()))
        return ObjectScalar{value.toDouble()};
    return std::nullopt;
}

inline std::optional<domain::engineering::ObjectTypeRef> parseTypeRef(const QJsonValue &value)
{
    using namespace domain::engineering;
    if (!value.isObject()) return std::nullopt;
    const auto ref = value.toObject();
    if (ref.size() != 2 || !ref.value(QStringLiteral("id")).isString() ||
        !ref.value(QStringLiteral("version")).isString()) return std::nullopt;
    ObjectTypeRef parsed{{ref.value(QStringLiteral("id")).toString().toStdString()},
                         ref.value(QStringLiteral("version")).toString().toStdString()};
    if (!isCanonicalId(parsed.id.value) || !isExactObjectVersion(parsed.version)) return std::nullopt;
    return parsed;
}

inline std::optional<std::uint32_t> parsePartCount(const QJsonValue &value)
{
    if (!value.isDouble()) return std::nullopt;
    const double n = value.toDouble();
    if (!std::isfinite(n) || n < 0 || n != std::floor(n) ||
        n > static_cast<double>(std::numeric_limits<std::uint32_t>::max())) return std::nullopt;
    return static_cast<std::uint32_t>(n);
}

inline bool parseObjectType(const QJsonObject &json,
                            domain::engineering::ObjectTypeDefinition *out)
{
    using namespace domain::engineering;
    if (!out || !json.value(QStringLiteral("members")).isArray()) return false;
    if (json.value(QStringLiteral("status")).toString() != QStringLiteral("draft")) return false;
    const QString kind = json.value(QStringLiteral("kind")).toString(QStringLiteral("atomic"));
    if (kind != QStringLiteral("atomic") && kind != QStringLiteral("composite")) return false;
    if (json.contains(QStringLiteral("kind")) && !json.value(QStringLiteral("kind")).isString()) return false;
    if (json.contains(QStringLiteral("description")) &&
        !json.value(QStringLiteral("description")).isString()) return false;
    ObjectTypeDefinition type;
    type.id.value = json.value(QStringLiteral("id")).toString().toStdString();
    type.version = json.value(QStringLiteral("version")).toString().toStdString();
    type.name = json.value(QStringLiteral("name")).toString().toStdString();
    for (const auto &v : json.value(QStringLiteral("members")).toArray()) {
        if (!v.isObject()) return false;
        const auto m = v.toObject();
        if (!m.value(QStringLiteral("configurable")).isBool() ||
            (m.contains(QStringLiteral("unit")) && !m.value(QStringLiteral("unit")).isString()) ||
            (m.contains(QStringLiteral("description")) && !m.value(QStringLiteral("description")).isString()))
            return false;
        ObjectMemberDefinition member;
        member.id.value = m.value(QStringLiteral("id")).toString().toStdString();
        member.name = m.value(QStringLiteral("name")).toString().toStdString();
        member.configurable = m.value(QStringLiteral("configurable")).toBool();
        if (!m.value(QStringLiteral("required")).isUndefined() &&
            !m.value(QStringLiteral("required")).isBool()) return false;
        member.required = m.value(QStringLiteral("required")).toBool();
        member.unit = m.value(QStringLiteral("unit")).toString().toStdString();
        const QString category = m.value(QStringLiteral("category")).toString();
        if (category == QStringLiteral("parameter"))
            member.category = ObjectMemberCategory::Parameter;
        else if (category == QStringLiteral("configuration"))
            member.category = ObjectMemberCategory::Configuration;
        else if (category == QStringLiteral("measurement"))
            member.category = ObjectMemberCategory::Measurement;
        else return false;
        const QString valueType = m.value(QStringLiteral("valueType")).toString();
        if (valueType == QStringLiteral("number")) member.valueType = ObjectValueType::Number;
        else if (valueType == QStringLiteral("integer")) member.valueType = ObjectValueType::Integer;
        else if (valueType == QStringLiteral("boolean")) member.valueType = ObjectValueType::Boolean;
        else if (valueType == QStringLiteral("string")) member.valueType = ObjectValueType::String;
        else return false;
        if (m.contains(QStringLiteral("constraints"))) {
            const auto raw = m.value(QStringLiteral("constraints"));
            if (!raw.isObject()) return false;
            const auto c = raw.toObject();
            for (auto it = c.constBegin(); it != c.constEnd(); ++it)
                if (it.key() != QStringLiteral("minimum") &&
                    it.key() != QStringLiteral("maximum") &&
                    it.key() != QStringLiteral("allowedValues")) return false;
            for (const auto &key : {QStringLiteral("minimum"), QStringLiteral("maximum")}) {
                if (!c.contains(key)) continue;
                const auto value = readScalar(c.value(key), member.valueType);
                if (!value) return false;
                if (key == QStringLiteral("minimum")) member.constraints.minimum = *value;
                else member.constraints.maximum = *value;
            }
            if (c.contains(QStringLiteral("allowedValues"))) {
                const auto values = c.value(QStringLiteral("allowedValues"));
                if (!values.isArray() || values.toArray().isEmpty()) return false;
                for (const auto &v : values.toArray()) {
                    const auto scalar = readScalar(v, member.valueType);
                    if (!scalar) return false;
                    member.constraints.allowedValues.push_back(*scalar);
                }
            }
        }
        if (m.contains(QStringLiteral("defaultValue"))) {
            auto value = readScalar(m.value(QStringLiteral("defaultValue")), member.valueType);
            if (!value) return false;
            member.defaultValue = *value;
        }
        type.members.push_back(std::move(member));
    }
    type.kind = kind == QStringLiteral("composite") ? ObjectTypeKind::Composite : ObjectTypeKind::Atomic;
    if (json.contains(QStringLiteral("baseTypeRef"))) {
        const auto base = parseTypeRef(json.value(QStringLiteral("baseTypeRef")));
        if (!base) return false;
        type.baseTypeRef = *base;
    }
    if (json.contains(QStringLiteral("parts"))) {
        const auto raw = json.value(QStringLiteral("parts"));
        if (!raw.isArray()) return false;
        for (const auto &v : raw.toArray()) {
            if (!v.isObject()) return false;
            const auto role = v.toObject();
            if (role.size() != 5 || !role.value(QStringLiteral("id")).isString() ||
                !role.value(QStringLiteral("name")).isString() ||
                !role.contains(QStringLiteral("max"))) return false;
            const auto ref = parseTypeRef(role.value(QStringLiteral("typeRef")));
            const auto min = parsePartCount(role.value(QStringLiteral("min")));
            const auto max = role.value(QStringLiteral("max"));
            if (!ref || !min || (!max.isNull() && !parsePartCount(max))) return false;
            ObjectPartDeclaration part;
            part.id.value = role.value(QStringLiteral("id")).toString().toStdString();
            part.name = role.value(QStringLiteral("name")).toString().toStdString();
            part.typeRef = *ref;
            part.minimum = *min;
            part.maximum = max.isNull() ? std::nullopt : parsePartCount(max);
            type.parts.push_back(std::move(part));
        }
    }
    if (!validateObjectType(type).empty()) return false;
    *out = std::move(type);
    return true;
}

// Preview and commit use the same normalization and validation. Preview
// returns concrete IDs, which callers submit unchanged for the actual edit.
inline bool normalizeObjectType(const QJsonObject &request, QJsonObject *out, QString *error)
{
    if (!out) return false;
    if (error) error->clear();
    QJsonObject normalized;
    if ((request.contains(QStringLiteral("id")) && !request.value(QStringLiteral("id")).isString()) ||
        (request.contains(QStringLiteral("version")) && !request.value(QStringLiteral("version")).isString()) ||
        (request.contains(QStringLiteral("kind")) &&
            request.value(QStringLiteral("kind")).toString() != QStringLiteral("atomic") &&
            request.value(QStringLiteral("kind")).toString() != QStringLiteral("composite")) ||
        (request.contains(QStringLiteral("status")) && request.value(QStringLiteral("status")).toString() != QStringLiteral("draft"))) {
        if (error) *error = QStringLiteral("OBJECT_TYPE_IDENTITY_INVALID");
        return false;
    }
    const QString id = request.value(QStringLiteral("id")).toString();
    normalized.insert(QStringLiteral("id"), id.isEmpty()
        ? QString::fromStdString(domain::engineering::generateCanonicalId().value) : id);
    normalized.insert(QStringLiteral("name"), request.value(QStringLiteral("name")));
    normalized.insert(QStringLiteral("version"),
                      request.value(QStringLiteral("version")).toString(QStringLiteral("1.0.0")));
    normalized.insert(QStringLiteral("kind"),
        request.value(QStringLiteral("kind")).toString(QStringLiteral("atomic")));
    if (request.contains(QStringLiteral("baseTypeRef")))
        normalized.insert(QStringLiteral("baseTypeRef"), request.value(QStringLiteral("baseTypeRef")));
    normalized.insert(QStringLiteral("status"), QStringLiteral("draft"));
    if (request.contains(QStringLiteral("description")))
        normalized.insert(QStringLiteral("description"), request.value(QStringLiteral("description")));
    const QJsonValue rawMembers = request.value(QStringLiteral("members"));
    if (!rawMembers.isArray()) {
        if (error) *error = QStringLiteral("OBJECT_TYPE_MEMBERS_REQUIRED");
        return false;
    }
    QJsonArray members;
    for (const auto &v : rawMembers.toArray()) {
        if (!v.isObject()) {
            if (error) *error = QStringLiteral("OBJECT_TYPE_MEMBER_INVALID");
            return false;
        }
        const QJsonObject raw = v.toObject();
        QJsonObject member;
        if (raw.contains(QStringLiteral("id")) && !raw.value(QStringLiteral("id")).isString()) {
            if (error) *error = QStringLiteral("OBJECT_MEMBER_IDENTITY_INVALID");
            return false;
        }
        const QString mid = raw.value(QStringLiteral("id")).toString();
        member.insert(QStringLiteral("id"), mid.isEmpty()
            ? QString::fromStdString(domain::engineering::generateCanonicalId().value) : mid);
        member.insert(QStringLiteral("name"), raw.value(QStringLiteral("name")));
        member.insert(QStringLiteral("category"), raw.value(QStringLiteral("category")));
        member.insert(QStringLiteral("valueType"), raw.value(QStringLiteral("valueType")));
        if (!raw.value(QStringLiteral("configurable")).isBool()) {
            if (error) *error = QStringLiteral("OBJECT_MEMBER_CONFIGURABLE_REQUIRED");
            return false;
        }
        member.insert(QStringLiteral("configurable"), raw.value(QStringLiteral("configurable")));
        if (raw.contains(QStringLiteral("required"))) {
            if (!raw.value(QStringLiteral("required")).isBool()) {
                if (error) *error = QStringLiteral("OBJECT_MEMBER_REQUIRED_FLAG_INVALID");
                return false;
            }
            member.insert(QStringLiteral("required"), raw.value(QStringLiteral("required")));
        }
        if (raw.contains(QStringLiteral("unit")))
            member.insert(QStringLiteral("unit"), raw.value(QStringLiteral("unit")));
        if (raw.contains(QStringLiteral("defaultValue")))
            member.insert(QStringLiteral("defaultValue"), raw.value(QStringLiteral("defaultValue")));
        if (raw.contains(QStringLiteral("constraints")))
            member.insert(QStringLiteral("constraints"), raw.value(QStringLiteral("constraints")));
        if (raw.contains(QStringLiteral("description")))
            member.insert(QStringLiteral("description"), raw.value(QStringLiteral("description")));
        members.append(member);
    }
    normalized.insert(QStringLiteral("members"), members);
    if (request.contains(QStringLiteral("parts"))) {
        const auto rawParts = request.value(QStringLiteral("parts"));
        if (!rawParts.isArray()) {
            if (error) *error = QStringLiteral("OBJECT_PART_ROLES_INVALID");
            return false;
        }
        QJsonArray roles;
        for (const auto &value : rawParts.toArray()) {
            if (!value.isObject()) {
                if (error) *error = QStringLiteral("OBJECT_PART_ROLE_INVALID");
                return false;
            }
            auto role = value.toObject();
            if (role.contains(QStringLiteral("id")) && !role.value(QStringLiteral("id")).isString()) {
                if (error) *error = QStringLiteral("OBJECT_PART_ROLE_IDENTITY_INVALID");
                return false;
            }
            if (role.value(QStringLiteral("id")).toString().isEmpty())
                role.insert(QStringLiteral("id"),
                    QString::fromStdString(domain::engineering::generateCanonicalId().value));
            roles.append(role);
        }
        normalized.insert(QStringLiteral("parts"), roles);
    }
    domain::engineering::ObjectTypeDefinition parsed;
    if (!parseObjectType(normalized, &parsed)) {
        if (error) *error = QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID");
        return false;
    }

    *out = normalized;
    return true;
}

inline bool validateObjectTypeGraph(const QJsonArray &types,
    domain::engineering::ObjectTypeGraphResolution *effective, QString *error)
{
    std::vector<domain::engineering::ObjectTypeDefinition> definitions;
    definitions.reserve(static_cast<size_t>(types.size()));
    for (const auto &value : types) {
        domain::engineering::ObjectTypeDefinition type;
        if (!value.isObject() || !parseObjectType(value.toObject(), &type)) {
            if (error) *error = QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID");
            return false;
        }
        definitions.push_back(std::move(type));
    }
    auto result = domain::engineering::resolveObjectTypeGraph(definitions);
    if (!result.issues.empty()) {
        const auto &issue = result.issues.front();
        if (error) *error = QString::fromStdString(issue.code + " ["
            + issue.type.first + "@" + issue.type.second +
            (issue.elementId.empty() ? "" : " / " + issue.elementId) + "]");
        return false;
    }
    if (effective) *effective = std::move(result);
    return true;
}

// Type references are canonical id+version pairs, never display names.
// Recursively inspect the definitions/objects slots so an existing reference
// cannot be missed when application roles are stored in a nested array.
inline bool containsExactTypeRef(const QJsonValue &value, const QString &typeId,
                                 const QString &version)
{
    if (value.isArray()) {
        for (const auto &child : value.toArray())
            if (containsExactTypeRef(child, typeId, version)) return true;
    } else if (value.isObject()) {
        const auto object = value.toObject();
        for (const auto &key : {QStringLiteral("typeRef"), QStringLiteral("baseTypeRef")}) {
            const auto reference = object.value(key).toObject();
            if (reference.value(QStringLiteral("id")).toString() == typeId &&
                reference.value(QStringLiteral("version")).toString() == version)
                return true;
        }
        for (auto it = object.constBegin(); it != object.constEnd(); ++it)
            if (containsExactTypeRef(it.value(), typeId, version)) return true;
    }
    return false;
}

inline QJsonValue scalarToJson(const domain::engineering::ObjectScalar &value)
{
    if (const auto *n = std::get_if<double>(&value)) return QJsonValue(*n);
    if (const auto *n = std::get_if<std::int64_t>(&value))
        return QJsonValue(static_cast<qint64>(*n));
    if (const auto *b = std::get_if<bool>(&value)) return QJsonValue(*b);
    return QJsonValue(QString::fromStdString(std::get<std::string>(value)));
}

// Presentation-only effective projection returned by preview. The normalized
// authored definition stays separate and is the only object persisted.
inline std::optional<domain::engineering::ObjectTypeDefinition> effectiveObjectType(
    const QJsonArray &types, const QString &id, const QString &version)
{
    domain::engineering::ObjectTypeGraphResolution graph;
    if (!validateObjectTypeGraph(types,&graph,nullptr)) return std::nullopt;
    const auto it=graph.effective.find({id.toStdString(),version.toStdString()});
    if (it==graph.effective.end()) return std::nullopt;
    return it->second;
}

inline bool parseObjectOverrides(const QJsonObject &values,
    const domain::engineering::ObjectTypeDefinition &type,
    std::map<std::string,domain::engineering::ObjectScalar> *out, QString *error)
{
    if (!out) return false;
    for (auto it=values.constBegin();it!=values.constEnd();++it) {
        const auto member=std::find_if(type.members.begin(),type.members.end(),
            [&](const auto &m){return m.id.value==it.key().toStdString();});
        if (member==type.members.end()) {
            if (error) *error=QStringLiteral("OBJECT_INSTANCE_UNKNOWN_MEMBER");
            return false;
        }
        const auto scalar=readScalar(it.value(),member->valueType);
        if (!scalar) {
            if (error) *error=QStringLiteral("OBJECT_INSTANCE_PARAMETER_TYPE_INVALID");
            return false;
        }
        out->emplace(member->id.value,*scalar);
    }
    return true;
}

inline bool validateObjectInstances(const QJsonArray &items,
    const domain::engineering::ObjectTypeGraphResolution &graph,QString *error)
{
    using namespace domain::engineering;
    std::vector<IndustrialObjectInstance> instances;
    instances.reserve(static_cast<size_t>(items.size()));
    for (const auto &v:items) {
        if (!v.isObject()) {if(error)*error=QStringLiteral("OBJECT_INSTANCE_CONTRACT_INVALID");return false;}
        const auto raw=v.toObject();
        const auto ref=parseTypeRef(raw.value(QStringLiteral("typeRef")));
        if (!ref || raw.value(QStringLiteral("status")).toString()!=QStringLiteral("draft") ||
            !raw.value(QStringLiteral("parameterValues")).isObject()) {
            if(error)*error=QStringLiteral("OBJECT_INSTANCE_CONTRACT_INVALID");return false;
        }
        const auto type=graph.effective.find(objectTypeKey(*ref));
        if (type==graph.effective.end()) {if(error)*error=QStringLiteral("OBJECT_TYPE_VERSION_NOT_FOUND");return false;}
        IndustrialObjectInstance object;
        object.id.value=raw.value(QStringLiteral("id")).toString().toStdString();
        object.name=raw.value(QStringLiteral("name")).toString().toStdString();
        object.typeRef=*ref;
        if (!parseObjectOverrides(raw.value(QStringLiteral("parameterValues")).toObject(),type->second,
                                  &object.parameterValues,error)) return false;
        if (raw.contains(QStringLiteral("owner"))) {
            const auto owner=raw.value(QStringLiteral("owner")).toObject();
            if (owner.size()!=2 || !owner.value(QStringLiteral("parentId")).isString() ||
                !owner.value(QStringLiteral("partRoleId")).isString()) {
                if(error)*error=QStringLiteral("OBJECT_OWNER_CONTRACT_INVALID"); return false;
            }
            object.owner=ObjectPartOwner{{owner.value(QStringLiteral("parentId")).toString().toStdString()},
                {owner.value(QStringLiteral("partRoleId")).toString().toStdString()}};
        }
        instances.push_back(std::move(object));
    }
    const auto result=validateObjectInstanceGraph(graph,instances);
    if (!result.issues.empty()) {
        const auto &i=result.issues.front();
        if(error)*error=QString::fromStdString(i.code+" ["+i.instanceId+" / "+i.elementId+"]");
        return false;
    }
    return true;
}

inline QJsonObject serializeObjectInstance(const domain::engineering::IndustrialObjectInstance &instance)
{
    QJsonObject values;
    for (const auto &[id,value]:instance.parameterValues)
        values.insert(QString::fromStdString(id),scalarToJson(value));
    QJsonObject item{{QStringLiteral("id"),QString::fromStdString(instance.id.value)},
        {QStringLiteral("name"),QString::fromStdString(instance.name)},{QStringLiteral("status"),QStringLiteral("draft")},
        {QStringLiteral("typeRef"),QJsonObject{
            {QStringLiteral("id"),QString::fromStdString(instance.typeRef.id.value)},
            {QStringLiteral("version"),QString::fromStdString(instance.typeRef.version)}}},
        {QStringLiteral("parameterValues"),values}};
    if (instance.owner) item.insert(QStringLiteral("owner"),QJsonObject{
        {QStringLiteral("parentId"),QString::fromStdString(instance.owner->parentId.value)},
        {QStringLiteral("partRoleId"),QString::fromStdString(instance.owner->partRoleId.value)}});
    return item;
}

inline QJsonObject objectTypeEffectiveProjection(const domain::engineering::ObjectTypeDefinition &type)
{
    using namespace domain::engineering;
    QJsonArray members;
    for (const auto &m : type.members) {
        const auto category = m.category == ObjectMemberCategory::Parameter ? QStringLiteral("parameter") :
            m.category == ObjectMemberCategory::Configuration ? QStringLiteral("configuration") : QStringLiteral("measurement");
        QString valueType;
        switch (m.valueType) {
        case ObjectValueType::Number: valueType = QStringLiteral("number"); break;
        case ObjectValueType::Integer: valueType = QStringLiteral("integer"); break;
        case ObjectValueType::Boolean: valueType = QStringLiteral("boolean"); break;
        case ObjectValueType::String: valueType = QStringLiteral("string"); break;
        }
        QJsonObject obj{{QStringLiteral("id"), QString::fromStdString(m.id.value)},
            {QStringLiteral("name"),QString::fromStdString(m.name)},
            {QStringLiteral("category"),category},{QStringLiteral("valueType"),valueType},
            {QStringLiteral("unit"),QString::fromStdString(m.unit)},
            {QStringLiteral("configurable"),m.configurable},{QStringLiteral("required"),m.required}};
        if (m.defaultValue) obj.insert(QStringLiteral("defaultValue"),scalarToJson(*m.defaultValue));
        QJsonObject constraints;
        if (m.constraints.minimum) constraints.insert(QStringLiteral("minimum"),scalarToJson(*m.constraints.minimum));
        if (m.constraints.maximum) constraints.insert(QStringLiteral("maximum"),scalarToJson(*m.constraints.maximum));
        if (!m.constraints.allowedValues.empty()) {
            QJsonArray values;
            for (const auto &v : m.constraints.allowedValues) values.append(scalarToJson(v));
            constraints.insert(QStringLiteral("allowedValues"),values);
        }
        if (!constraints.isEmpty()) obj.insert(QStringLiteral("constraints"),constraints);
        members.append(obj);
    }
    QJsonArray parts;
    for (const auto &p : type.parts) {
        parts.append(QJsonObject{
            {QStringLiteral("id"), QString::fromStdString(p.id.value)},
            {QStringLiteral("name"), QString::fromStdString(p.name)},
            {QStringLiteral("typeRef"), QJsonObject{
                {QStringLiteral("id"), QString::fromStdString(p.typeRef.id.value)},
                {QStringLiteral("version"), QString::fromStdString(p.typeRef.version)}}},
            {QStringLiteral("min"),static_cast<qint64>(p.minimum)},
            {QStringLiteral("max"),p.maximum ? QJsonValue(static_cast<qint64>(*p.maximum)) : QJsonValue(QJsonValue::Null)}});
    }
    return QJsonObject{{QStringLiteral("members"),members},{QStringLiteral("parts"),parts}};
}

inline bool structuralObjectTypeChange(const QJsonObject &before,const QJsonObject &after)
{
    return before.value(QStringLiteral("members")) != after.value(QStringLiteral("members")) ||
        before.value(QStringLiteral("parts")).toArray() != after.value(QStringLiteral("parts")).toArray() ||
        before.value(QStringLiteral("baseTypeRef")) != after.value(QStringLiteral("baseTypeRef")) ||
        before.value(QStringLiteral("kind")).toString(QStringLiteral("atomic")) !=
            after.value(QStringLiteral("kind")).toString(QStringLiteral("atomic"));
}

}  // namespace huayan::designer::objectdraft
