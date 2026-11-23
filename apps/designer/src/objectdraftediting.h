#pragma once

#include <huayan/domain/engineering/IndustrialObjectModel.h>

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

// Draft industrial objects have no complete application-member mapping or
// RuntimeSnapshot projection yet. Never silently package them as executable.
inline bool hasUnresolvedIndustrialDrafts(const QByteArray &canonicalBytes)
{
    const QJsonDocument doc = QJsonDocument::fromJson(canonicalBytes);
    if (!doc.isObject()) return false;  // Ordinary canonical reader rejects this separately.
    const QJsonObject content = doc.object().value(QStringLiteral("content")).toObject();
    const QJsonObject definitions = content.value(QStringLiteral("definitions")).toObject();
    const QJsonObject objects = content.value(QStringLiteral("objects")).toObject();
    const QJsonValue types = definitions.value(QStringLiteral("objectTypes"));
    const QJsonValue instances = objects.value(QStringLiteral("instances"));
    return (!types.isUndefined() && (!types.isArray() || !types.toArray().isEmpty()))
        || (!instances.isUndefined() && (!instances.isArray() || !instances.toArray().isEmpty()));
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
            n >= static_cast<double>(std::numeric_limits<std::int64_t>::min()) &&
            n < 9223372036854775808.0)
            return ObjectScalar{static_cast<std::int64_t>(n)};
    }
    if (type == ObjectValueType::Number && value.isDouble() &&
        std::isfinite(value.toDouble()))
        return ObjectScalar{value.toDouble()};
    return std::nullopt;
}

inline bool parseObjectType(const QJsonObject &json,
                            domain::engineering::ObjectTypeDefinition *out)
{
    using namespace domain::engineering;
    if (!out || !json.value(QStringLiteral("members")).isArray()) return false;
    if (json.value(QStringLiteral("status")).toString() != QStringLiteral("draft") ||
        json.value(QStringLiteral("kind")).toString() != QStringLiteral("atomic")) return false;
    ObjectTypeDefinition type;
    type.id.value = json.value(QStringLiteral("id")).toString().toStdString();
    type.version = json.value(QStringLiteral("version")).toString().toStdString();
    type.name = json.value(QStringLiteral("name")).toString().toStdString();
    for (const auto &v : json.value(QStringLiteral("members")).toArray()) {
        if (!v.isObject()) return false;
        const auto m = v.toObject();
        if (!m.value(QStringLiteral("configurable")).isBool()) return false;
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
        if (m.contains(QStringLiteral("defaultValue"))) {
            auto value = readScalar(m.value(QStringLiteral("defaultValue")), member.valueType);
            if (!value) return false;
            member.defaultValue = *value;
        }
        type.members.push_back(std::move(member));
    }
    if (!validateObjectType(type).empty()) return false;
    *out = std::move(type);
    return true;
}

inline QJsonValue scalarToJson(const domain::engineering::ObjectScalar &value)
{
    if (const auto *n = std::get_if<double>(&value)) return QJsonValue(*n);
    if (const auto *n = std::get_if<std::int64_t>(&value))
        return QJsonValue(static_cast<qint64>(*n));
    if (const auto *b = std::get_if<bool>(&value)) return QJsonValue(*b);
    return QJsonValue(QString::fromStdString(std::get<std::string>(value)));
}

}  // namespace huayan::designer::objectdraft
