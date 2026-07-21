#ifndef HUAYAN_IEC61499_COMPOSITEFBTYPEDEFINITION_H
#define HUAYAN_IEC61499_COMPOSITEFBTYPEDEFINITION_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QVector>

#include "Connection.h"
#include "FBTypeDefinition.h"

/// @brief 子 FB 实例描述（用于 CompositeFB 类型定义中的内部网络）
///
/// 在 CompositeFBTypeDefinition 的 InternalFBNetwork 中引用已注册的 FBTypeDefinition。
struct FBChildInstance
{
    QString instanceName;   ///< 实例名（如 "fb1", "aiBlock1"）
    QString typeName;       ///< 类型名（引用 FBTypeRegistry 中的定义，如 "AIBlock", "R_TRIG"）

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("instanceName")] = instanceName;
        obj[QStringLiteral("typeName")]     = typeName;
        return obj;
    }

    static FBChildInstance fromJson(const QJsonObject &json)
    {
        FBChildInstance inst;
        inst.instanceName = json.value(QStringLiteral("instanceName")).toString();
        inst.typeName     = json.value(QStringLiteral("typeName")).toString();
        return inst;
    }

    bool operator==(const FBChildInstance &other) const
    {
        return instanceName == other.instanceName && typeName == other.typeName;
    }
};

/// @brief 复合功能块内部网络拓扑
///
/// 描述 Composite Function Block 内部的子 FB 实例列表及各 FB 之间的连接拓扑。
/// 连接复用 Connection.h 中定义的 EventConnection / DataConnection 结构。
/// 连接中的 sourceBlock / targetBlock 字段引用 FBChildInstance::instanceName。
struct InternalFBNetwork
{
    QVector<FBChildInstance> children;              ///< 子 FB 实例列表
    QVector<EventConnection> eventConnections;      ///< 子 FB 之间的事件连接
    QVector<DataConnection> dataConnections;        ///< 子 FB 之间的数据连接

    QJsonObject toJson() const
    {
        QJsonObject obj;
        QJsonArray chArr, ecArr, dcArr;
        for (const auto &c : children)         chArr.append(c.toJson());
        for (const auto &c : eventConnections)  ecArr.append(c.toJson());
        for (const auto &c : dataConnections)   dcArr.append(c.toJson());
        obj[QStringLiteral("children")]         = chArr;
        obj[QStringLiteral("eventConnections")] = ecArr;
        obj[QStringLiteral("dataConnections")]  = dcArr;
        return obj;
    }

    static InternalFBNetwork fromJson(const QJsonObject &json)
    {
        InternalFBNetwork net;
        for (const auto &v : json.value(QStringLiteral("children")).toArray())
            net.children.append(FBChildInstance::fromJson(v.toObject()));
        for (const auto &v : json.value(QStringLiteral("eventConnections")).toArray())
            net.eventConnections.append(EventConnection::fromJson(v.toObject()));
        for (const auto &v : json.value(QStringLiteral("dataConnections")).toArray())
            net.dataConnections.append(DataConnection::fromJson(v.toObject()));
        return net;
    }

    bool isValid() const;
    bool operator==(const InternalFBNetwork &other) const;
};

/// @brief 复合功能块类型定义
///
/// 扩展 FBTypeDefinition，添加内部网络拓扑（InternalFBNetwork）。
/// meta 字段复用 FBTypeDefinition，提供类型名和端口定义。
/// Composite 类型的 category 应为 "composite"。
struct CompositeFBTypeDefinition
{
    FBTypeDefinition meta;              ///< 复合块的元信息（类型名、端口定义）
    InternalFBNetwork internalNetwork;  ///< 内部网络拓扑

    QJsonObject toJson() const
    {
        QJsonObject obj = meta.toJson();
        obj[QStringLiteral("internalNetwork")] = internalNetwork.toJson();
        return obj;
    }

    static CompositeFBTypeDefinition fromJson(const QJsonObject &json)
    {
        CompositeFBTypeDefinition def;
        def.meta = FBTypeDefinition::fromJson(json);
        def.internalNetwork = InternalFBNetwork::fromJson(
            json.value(QStringLiteral("internalNetwork")).toObject());
        return def;
    }

    bool isValid() const;
    bool operator==(const CompositeFBTypeDefinition &other) const;
};

Q_DECLARE_METATYPE(FBChildInstance)
Q_DECLARE_METATYPE(InternalFBNetwork)
Q_DECLARE_METATYPE(CompositeFBTypeDefinition)

#endif // HUAYAN_IEC61499_COMPOSITEFBTYPEDEFINITION_H
