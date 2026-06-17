#ifndef HUAYAN_IEC61499_SERIALIZER_H
#define HUAYAN_IEC61499_SERIALIZER_H

#include "CompositeFBTypeDefinition.h"
#include "FBTypeDefinition.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QObject>
#include <QVector>

class DeviceModel;

/// @brief DeviceModel ↔ JSON 双向序列化器
///
/// 支持完整的层级往返：
///   Device → Resource → FBNetwork → FunctionBlock → Ports + Connections
///
/// 往返一致性保证：
///   serialize → deserialize → serialize 产生字节级相同的 JSON 输出
///
/// 使用方式：
/// @code
///   // 序列化
///   QJsonDocument doc = Serializer::serialize(&myDevice);
///   QByteArray json = doc.toJson(QJsonDocument::Compact);
///
///   // 反序列化
///   DeviceModel *restored = Serializer::deserialize(QJsonDocument::fromJson(json), nullptr);
///   QJsonDocument doc2 = Serializer::serialize(restored);
///   QVERIFY(doc.toJson() == doc2.toJson());
/// @endcode
class Serializer
{
public:
    Serializer() = delete;

    /// @brief 将 DeviceModel 完整层级序列化为 JSON 文档
    static QJsonDocument serialize(const DeviceModel *model);

    /// @brief 从 JSON 文档反序列化为 DeviceModel 完整层级
    /// @param doc    输入的 JSON 文档
    /// @param parent QObject 父对象（通常为 nullptr，调用者负责生命周期）
    /// @return 新创建的 DeviceModel 指针
    static DeviceModel *deserialize(const QJsonDocument &doc,
                                    QObject *parent = nullptr);

    /// @brief 将 FBTypeDefinition 数组序列化为 JSON 数组
    static QJsonArray serializeFBTypeDefinitions(
        const QVector<FBTypeDefinition> &types);

    /// @brief 从 JSON 数组反序列化为 FBTypeDefinition 数组
    /// @details 无效条目（缺少 typeName）会被记录并跳过，category 为空时默认 "basic"
    static QVector<FBTypeDefinition> deserializeFBTypeDefinitions(
        const QJsonArray &json);

    /// @brief 将 CompositeFBTypeDefinition 数组序列化为 JSON 数组
    static QJsonArray serializeCompositeFBTypeDefinitions(
        const QVector<CompositeFBTypeDefinition> &types);

    /// @brief 从 JSON 数组反序列化为 CompositeFBTypeDefinition 数组
    /// @details 无效条目（缺少 typeName）会被记录并跳过，category 为空时默认 "composite"
    static QVector<CompositeFBTypeDefinition> deserializeCompositeFBTypeDefinitions(
        const QJsonArray &json);

private:
    /// 根据 JSON 中的 fbType 创建正确子类实例
    static class FunctionBlock *createFBFromJson(const QJsonObject &json,
                                                  QObject *parent);
};

#endif // HUAYAN_IEC61499_SERIALIZER_H
