#include "adapter/ProjectDocumentModelAdapter.h"

#include "CompositeFBTypeDefinition.h"
#include "Serializer.h"
#include "FBTypeRegistry.h"
#include "SIFBRegistry.h"

#include <QJsonDocument>

// ── DeviceModel ↔ ProjectDocument JSON 桥接 ──────────────────

QJsonObject ProjectDocumentModelAdapter::deviceModelToJson(
    const DeviceModel *model)
{
    if (!model)
        return QJsonObject();

    const QJsonDocument doc = Serializer::serialize(model);
    if (doc.isNull() || !doc.isObject())
        return QJsonObject();

    QJsonObject wrapped;
    wrapped[QStringLiteral("deviceModel")] = doc.object();
    return wrapped;
}

DeviceModel *ProjectDocumentModelAdapter::deviceModelFromJson(
    const QJsonObject &json)
{
    const QJsonObject inner =
        json.value(QStringLiteral("deviceModel")).toObject();

    if (inner.isEmpty())
        return nullptr;

    const QJsonDocument doc(inner);
    return Serializer::deserialize(doc, nullptr);
}

// ── FBType 定义桥接 ──────────────────────────────────────────

QJsonArray ProjectDocumentModelAdapter::fbTypesToJson(
    const FBTypeRegistry &registry,
    const SIFBRegistry &sifbRegistry)
{
    // 1. Collect basic/SIFB types (existing logic)
    QVector<FBTypeDefinition> allBasic;
    allBasic.append(registry.registeredTypes());
    allBasic.append(sifbRegistry.builtInTypes());

    // 2. Serialize basic/SIFB types
    QJsonArray result = Serializer::serializeFBTypeDefinitions(allBasic);

    // 3. Append composite types with the "internalNetwork" field
    QVector<CompositeFBTypeDefinition> composites = registry.compositeDefinitions();
    QJsonArray compositeArr = Serializer::serializeCompositeFBTypeDefinitions(composites);
    for (const auto &v : compositeArr)
        result.append(v);

    return result;
}

void ProjectDocumentModelAdapter::fbTypesFromJson(
    FBTypeRegistry &registry,
    const QJsonArray &json)
{
    // 1. Collect basic types (entries WITHOUT internalNetwork field)
    QJsonArray basicArr;
    QJsonArray compositeArr;
    for (const auto &v : json) {
        QJsonObject obj = v.toObject();
        if (obj.contains(QStringLiteral("internalNetwork"))) {
            compositeArr.append(obj);
        } else {
            basicArr.append(obj);
        }
    }

    // 2. Load basic types (existing logic)
    QVector<FBTypeDefinition> basic = Serializer::deserializeFBTypeDefinitions(basicArr);
    registry.loadFromDefinitions(basic);

    // 3. Load composite types
    QVector<CompositeFBTypeDefinition> composites = Serializer::deserializeCompositeFBTypeDefinitions(compositeArr);
    for (const auto &def : composites)
        registry.registerType(def);
}


