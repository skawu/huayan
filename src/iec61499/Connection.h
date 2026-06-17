#ifndef HUAYAN_IEC61499_CONNECTION_H
#define HUAYAN_IEC61499_CONNECTION_H

#include <QJsonObject>
#include <QString>

/// @brief 事件连接
///
/// 描述两个功能块事件端口之间的连接关系。
/// 当源端口触发事件时，目标端口接收该事件。
struct EventConnection
{
    QString sourceBlock;    ///< 源功能块名称
    QString sourcePort;     ///< 源事件端口名称
    QString targetBlock;    ///< 目标功能块名称
    QString targetPort;     ///< 目标事件端口名称

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("sourceBlock")] = sourceBlock;
        obj[QStringLiteral("sourcePort")]  = sourcePort;
        obj[QStringLiteral("targetBlock")] = targetBlock;
        obj[QStringLiteral("targetPort")]  = targetPort;
        return obj;
    }

    static EventConnection fromJson(const QJsonObject &json)
    {
        EventConnection c;
        c.sourceBlock = json.value(QStringLiteral("sourceBlock")).toString();
        c.sourcePort  = json.value(QStringLiteral("sourcePort")).toString();
        c.targetBlock = json.value(QStringLiteral("targetBlock")).toString();
        c.targetPort  = json.value(QStringLiteral("targetPort")).toString();
        return c;
    }

    bool operator==(const EventConnection &other) const
    {
        return sourceBlock == other.sourceBlock
            && sourcePort == other.sourcePort
            && targetBlock == other.targetBlock
            && targetPort == other.targetPort;
    }
};

/// @brief 数据连接
///
/// 描述两个功能块数据端口之间的连接关系。
/// 当源数据端口值更新时，目标数据端口同步接收该值。
struct DataConnection
{
    QString sourceBlock;    ///< 源功能块名称
    QString sourcePort;     ///< 源数据端口名称
    QString targetBlock;    ///< 目标功能块名称
    QString targetPort;     ///< 目标数据端口名称

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("sourceBlock")] = sourceBlock;
        obj[QStringLiteral("sourcePort")]  = sourcePort;
        obj[QStringLiteral("targetBlock")] = targetBlock;
        obj[QStringLiteral("targetPort")]  = targetPort;
        return obj;
    }

    static DataConnection fromJson(const QJsonObject &json)
    {
        DataConnection c;
        c.sourceBlock = json.value(QStringLiteral("sourceBlock")).toString();
        c.sourcePort  = json.value(QStringLiteral("sourcePort")).toString();
        c.targetBlock = json.value(QStringLiteral("targetBlock")).toString();
        c.targetPort  = json.value(QStringLiteral("targetPort")).toString();
        return c;
    }

    bool operator==(const DataConnection &other) const
    {
        return sourceBlock == other.sourceBlock
            && sourcePort == other.sourcePort
            && targetBlock == other.targetBlock
            && targetPort == other.targetPort;
    }
};

#endif // HUAYAN_IEC61499_CONNECTION_H
