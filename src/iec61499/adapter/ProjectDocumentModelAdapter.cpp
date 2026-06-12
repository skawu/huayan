#include "adapter/ProjectDocumentModelAdapter.h"

#include "Serializer.h"
#include "FBTypeRegistry.h"
#include "SIFBRegistry.h"

#include <core/project/projectdocument.h>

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
    // 合并通用注册中心类型 + SIFB 内置类型
    QVector<FBTypeDefinition> allTypes = registry.registeredTypes();
    allTypes.append(sifbRegistry.builtInTypes());

    return Serializer::serializeFBTypeDefinitions(allTypes);
}

void ProjectDocumentModelAdapter::fbTypesFromJson(
    FBTypeRegistry &registry,
    const QJsonArray &json)
{
    const QVector<FBTypeDefinition> types =
        Serializer::deserializeFBTypeDefinitions(json);

    if (!types.isEmpty())
        registry.loadFromDefinitions(types);
}

// ── 完整文档桥接（便捷方法）───────────────────────────────────

bool ProjectDocumentModelAdapter::extractFromDocument(
    const ProjectDocument &doc,
    DeviceModel *&outDeviceModel,
    QVector<FBTypeDefinition> &outFbTypes)
{
    bool extracted = false;

    // ── 提取 DeviceModel ──
    if (!doc.deviceModel.isEmpty()) {
        outDeviceModel = deviceModelFromJson(doc.deviceModel);
        if (outDeviceModel)
            extracted = true;
    }

    // ── 提取 FBType 定义 ──
    // doc.fbTypes 为 QJsonObject，其中 "entries" 数组包含类型定义
    if (!doc.fbTypes.isEmpty()) {
        const QJsonArray fbArr =
            doc.fbTypes.value(QStringLiteral("entries")).toArray();

        if (!fbArr.isEmpty()) {
            outFbTypes = Serializer::deserializeFBTypeDefinitions(fbArr);
            if (!outFbTypes.isEmpty())
                extracted = true;
        }
    }

    return extracted;
}
