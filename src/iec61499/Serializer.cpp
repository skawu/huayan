#include "Serializer.h"

#include "Connection.h"
#include "DeviceModel.h"
#include "FBTypeDefinition.h"
#include "FbTypes.h"
#include "FunctionBlock.h"
#include "blocks/AIBlock.h"
#include "blocks/AOBlock.h"
#include "blocks/DIBlock.h"
#include "blocks/DOBlock.h"
#include "blocks/PIDBlock.h"

// ── 序列化 ────────────────────────────────────────────────────

QJsonDocument Serializer::serialize(const DeviceModel *model)
{
    if (!model)
        return QJsonDocument();

    QJsonObject root = model->toJson();
    return QJsonDocument(root);
}

// ── FBTypeDefinition 数组序列化 ──────────────────────────────

QJsonArray Serializer::serializeFBTypeDefinitions(
    const QVector<FBTypeDefinition> &types)
{
    QJsonArray arr;
    for (const auto &def : types)
        arr.append(def.toJson());
    return arr;
}

QVector<FBTypeDefinition> Serializer::deserializeFBTypeDefinitions(
    const QJsonArray &json)
{
    QVector<FBTypeDefinition> result;
    result.reserve(json.size());

    for (const auto &v : json) {
        const QJsonObject obj = v.toObject();

        // 验证：缺少 typeName 的条目跳过
        if (!obj.contains(QStringLiteral("typeName"))
            || obj.value(QStringLiteral("typeName")).toString().trimmed().isEmpty()) {
            qWarning() << "Serializer::deserializeFBTypeDefinitions: "
                           "skipping entry with missing or empty typeName";
            continue;
        }

        FBTypeDefinition def = FBTypeDefinition::fromJson(obj);

        // 默认 category
        if (def.category.isEmpty())
            def.category = QStringLiteral("basic");

        result.append(def);
    }

    return result;
}

// ── CompositeFBTypeDefinition 数组序列化 ─────────────────────

QJsonArray Serializer::serializeCompositeFBTypeDefinitions(
    const QVector<CompositeFBTypeDefinition> &types)
{
    QJsonArray arr;
    for (const auto &def : types)
        arr.append(def.toJson());
    return arr;
}

QVector<CompositeFBTypeDefinition> Serializer::deserializeCompositeFBTypeDefinitions(
    const QJsonArray &json)
{
    QVector<CompositeFBTypeDefinition> result;
    result.reserve(json.size());

    for (const auto &v : json) {
        const QJsonObject obj = v.toObject();

        if (!obj.contains(QStringLiteral("typeName"))
            || obj.value(QStringLiteral("typeName")).toString().trimmed().isEmpty()
            || !obj.contains(QStringLiteral("internalNetwork"))) {
            qWarning() << "Serializer::deserializeCompositeFBTypeDefinitions: "
                           "skipping entry with missing typeName or internalNetwork";
            continue;
        }

        CompositeFBTypeDefinition def = CompositeFBTypeDefinition::fromJson(obj);
        result.append(def);
    }

    return result;
}

// ── 反序列化 ──────────────────────────────────────────────────

DeviceModel *Serializer::deserialize(const QJsonDocument &doc,
                                     QObject *parent)
{
    if (doc.isNull() || !doc.isObject())
        return nullptr;

    const QJsonObject root = doc.object();

    auto *model = new DeviceModel(parent);
    model->setName(root.value(QStringLiteral("name")).toString(QStringLiteral("Device")));
    model->setDeviceId(root.value(QStringLiteral("deviceId")).toString());
    model->description = root.value(QStringLiteral("description")).toString();

    const QJsonArray rArr = root.value(QStringLiteral("resources")).toArray();
    for (const auto &rv : rArr) {
        const QJsonObject rObj = rv.toObject();
        auto *resource = new Resource(model);
        resource->setName(rObj.value(QStringLiteral("name")).toString(QStringLiteral("Resource")));

        if (rObj.contains(QStringLiteral("fbNetwork"))) {
            const QJsonObject netObj = rObj.value(QStringLiteral("fbNetwork")).toObject();
            FBNetwork *network = resource->fbNetwork(); // 懒创建
            network->setName(netObj.value(QStringLiteral("name")).toString(QStringLiteral("FBNetwork")));

            // 创建功能块实例
            const QJsonArray fbArr = netObj.value(QStringLiteral("functionBlocks")).toArray();
            for (const auto &fbv : fbArr) {
                FunctionBlock *fb = createFBFromJson(fbv.toObject(), network);
                if (fb)
                    network->functionBlocks.append(fb);
            }

            // 读取连接
            const QJsonArray ecArr = netObj.value(QStringLiteral("eventConnections")).toArray();
            const QJsonArray dcArr = netObj.value(QStringLiteral("dataConnections")).toArray();
            for (const auto &v : ecArr)
                network->eventConnections.append(EventConnection::fromJson(v.toObject()));
            for (const auto &v : dcArr)
                network->dataConnections.append(DataConnection::fromJson(v.toObject()));
        }

        model->resources.append(resource);
    }

    return model;
}

// ── FB 工厂 ───────────────────────────────────────────────────

FunctionBlock *Serializer::createFBFromJson(const QJsonObject &json,
                                            QObject *parent)
{
    const FBType type = fbTypeFromString(
        json.value(QStringLiteral("fbType")).toString());

    FunctionBlock *fb = nullptr;
    switch (type) {
    case FBType::BASIC: {
        // 检查 blockType 以确定具体 BasicFunctionBlock 子类
        const QString blockType = json.value(QStringLiteral("blockType")).toString();
        if (blockType == QLatin1StringView(AIBlock::BLOCK_TYPE)) {
            fb = new AIBlock(parent);
        } else if (blockType == QLatin1StringView(AOBlock::BLOCK_TYPE)) {
            fb = new AOBlock(parent);
        } else if (blockType == QLatin1StringView(DIBlock::BLOCK_TYPE)) {
            fb = new DIBlock(parent);
        } else if (blockType == QLatin1StringView(DOBlock::BLOCK_TYPE)) {
            fb = new DOBlock(parent);
        } else if (blockType == QLatin1StringView(PIDBlock::BLOCK_TYPE)) {
            fb = new PIDBlock(parent);
        } else {
            fb = new BasicFunctionBlock(parent);
        }
        break;
    }
    case FBType::COMPOSITE:
        fb = new CompositeFunctionBlock(parent);
        break;
    case FBType::SERVICE_INTERFACE:
        fb = new ServiceInterfaceFunctionBlock(parent);
        break;
    }

    if (fb)
        fb->fromJson(json);

    if (type == FBType::COMPOSITE) {
        auto *composite = qobject_cast<CompositeFunctionBlock *>(fb);
        if (composite && json.contains(QStringLiteral("children"))) {
            const QJsonArray chArr = json.value(QStringLiteral("children")).toArray();
            for (const auto &v : chArr) {
                FunctionBlock *child = createFBFromJson(v.toObject(), composite);
                if (child)
                    composite->children.append(child);
            }
        }
    }

    return fb;
}
